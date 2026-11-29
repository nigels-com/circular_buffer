# Bug: `circular_buffer_space_optimized` reads freed memory when the inserted value refers to one of its own elements

| | |
|---|---|
| **Component** | `boost/circular_buffer/space_optimized.hpp` |
| **Severity** | High: undefined behaviour (heap use-after-free) in ordinary-looking code |
| **Affects** | Every release that has `circular_buffer_space_optimized`. Reproduced on `develop` at 5d8bebb and on the C++11 working tree. |
| **Status** | Open. Already fixed for the new `emplace_back`/`emplace_front`; see [Fix](#fix). |
| **Related** | [bug-insert-aliasing-wrong-value.md](bug-insert-aliasing-wrong-value.md): a different aliasing bug in `circular_buffer` itself |

## Summary

Several operations take a value by reference, then call `check_low_capacity()` to make room
for it. If that call has to grow the internal buffer, it moves every element into new
storage and frees the old storage. If the value passed in was a reference to an element of
the same container, the reference now points into freed memory, and the element is then
copied from it.

Calls such as `cb.push_back(cb.front())` and `cb.resize(n, cb[0])` are well-defined for
`std::vector` and `std::deque`. Users reasonably expect them to work here too.

## Reproduction

```cpp
#include <boost/circular_buffer.hpp>
#include <string>

int main() {
    boost::circular_buffer_space_optimized<std::string> cb(100);  // maximum capacity 100
    cb.push_back(std::string(30, 'a'));
    cb.push_back(std::string(30, 'b'));  // size 2 == internal capacity 2: the next insertion grows
    cb.push_back(cb.front());            // reads the old, freed storage
}
```

Build with `-fsanitize=address`:

```
ERROR: AddressSanitizer: heap-use-after-free ...
    #0 ... in boost::allocator_construct<...>
    ...
    #N ... in circular_buffer_space_optimized<...>::push_back(const std::string&)
freed by thread T0 here:
    ... in circular_buffer<...>::set_capacity(...)
    ... in circular_buffer_space_optimized<...>::check_low_capacity(...)
```

Without a sanitizer, the result depends on the element type and the allocator. It might be
a silently wrong value, a crash, or nothing visible. With `int`, the freed memory usually
still holds the old value, so the bug goes unnoticed.

### Which operations are affected

Each operation below was run once with AddressSanitizer, on a buffer whose size equals its
internal capacity, with an argument that refers to an existing element:

| Operation | Result |
|---|---|
| `push_back(cb.front())` | use-after-free |
| `push_front(cb.back())` | use-after-free |
| `insert(pos, cb.back())` | use-after-free |
| `rinsert(pos, cb.front())` | use-after-free |
| `insert(pos, n, cb.back())` | use-after-free |
| `rinsert(pos, n, cb.front())` | use-after-free |
| `resize(n, cb.front())` | use-after-free (it calls `insert(end(), n, item)`) |
| `rresize(n, cb.back())` | use-after-free (it calls `rinsert(begin(), n, item)`) |
| `assign(n, cb.front())` | ok: `circular_buffer::assign` builds the new storage before freeing the old |
| `emplace_back(cb.front())`, `emplace_front(cb.back())` | ok in the working tree; see [Fix](#fix) |

The rvalue overloads (`push_back(T&&)` and similar) have the same structure. Passing
`std::move(cb.front())` is unusual, but it would read freed memory in the same way.

Inserting a range whose iterators point into the same container
(`insert(pos, first, last)`) is excluded. The standard containers make that a precondition
violation as well.

`circular_buffer` itself never reallocates in these operations, so it doesn't have this
bug. It has a different aliasing bug in `insert`/`rinsert`; see
[bug-insert-aliasing-wrong-value.md](bug-insert-aliasing-wrong-value.md).

## Root cause

Every affected wrapper in `space_optimized.hpp` has this shape (`push_back` shown):

```cpp
void push_back(param_value_type item) {   // item may refer to an element of *this
    check_low_capacity();                 // may reallocate: elements move, old storage is freed
    circular_buffer<T, Alloc>::push_back(item);  // reads item, which may now dangle
}
```

`check_low_capacity(n)` (around `space_optimized.hpp:1608`) calls
`circular_buffer::set_capacity()` when `size() + n` exceeds the internal capacity.
`set_capacity()` moves or copies the elements into a new allocation with
`uninitialized_move_if_noexcept`, then deallocates the old one. Nothing checks whether
`item` lives in that old allocation.

## Fix

The new `emplace_back`/`emplace_front` already use the following approach. Applying the
same idea to every affected operation fixes them:

```cpp
//! Would check_low_capacity() reallocate the internal buffer?
bool low_capacity_reallocates() const {
    return size() == circular_buffer<T, Alloc>::capacity() && size() < m_capacity_ctrl.capacity();
}

template <class... Args>
void emplace_back(Args&&... args) {
    if (low_capacity_reallocates()) {
        value_type item(std::forward<Args>(args)...);  // build the element while the arguments are valid
        check_low_capacity();
        circular_buffer<T, Alloc>::emplace_back(std::move(item));
    } else {
        check_low_capacity();
        circular_buffer<T, Alloc>::emplace_back(std::forward<Args>(args)...);
    }
}
```

For the existing operations, there are two options:

1. **Copy before growing, only when growth will happen.** `push_back(const T&)` becomes:

   ```cpp
   void push_back(param_value_type item) {
       if (low_capacity_reallocates()) {
           value_type tmp(item);
           check_low_capacity();
           circular_buffer<T, Alloc>::push_back(std::move(tmp));
       } else {
           check_low_capacity();
           circular_buffer<T, Alloc>::push_back(item);
       }
   }
   ```

   This costs one extra copy plus one move, and only on the calls that reallocate, which
   happens rarely because growth is geometric. `insert`, `rinsert`, `push_front` and the
   `(n, item)` forms need the same pattern. For the `(n, item)` forms the test is
   `size() + n > internal capacity`, and `check_low_capacity(n)` needs a matching helper
   that takes `n`.

2. **Only copy if `item` is inside the buffer**, by comparing its address against the
   storage range. This avoids the copy in the common case. However, it relies on pointer
   comparisons across unrelated objects, and on `to_address` working for fancy pointers. It
   is more intricate and not needed for performance. Option 1 is recommended.

The `T&&` overloads should get the same treatment, so `push_back(std::move(cb.front()))` is
also safe. The cost there is one extra move.

`resize` and `rresize` go through `insert(end(), n, item)`/`rinsert(begin(), n, item)`, so
fixing the `(n, item)` forms fixes them too.

### Exception safety

With option 1, the temporary is built before anything is changed. If its copy constructor
throws, the container is unchanged. That is stronger than the current basic guarantee.

## Tests to add

These go in `test/common.ipp`, so they also run for `circular_buffer`, where they must
already pass.

- For each affected operation, start with a buffer of `std::string` values long enough to
  be heap-allocated, whose size equals its internal capacity. Pass an element of the same
  buffer as the argument, and check the resulting contents.
- Run that for both the `const T&` and `T&&` overloads.
- Loop so the call that triggers growth is the aliasing call at several capacities. Note: a
  loop that alternates two operations can make every reallocation fall on the same one; the
  `emplace` aliasing test had to be split into separate loops for this reason.
- CI should build these tests at least once with `-fsanitize=address`. Otherwise
  `std::string`'s freed memory may still hold the old characters and the test passes anyway.

`test/common.ipp: emplace_aliasing_test` is the template to follow.
