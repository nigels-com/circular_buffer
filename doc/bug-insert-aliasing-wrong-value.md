# Bug: `insert`/`rinsert` store the wrong value when it refers to an element being shifted

| | |
|---|---|
| **Component** | `boost/circular_buffer/base.hpp`: `insert_item()`, `rinsert_impl()` |
| **Severity** | Medium: silently wrong contents. No memory error for `circular_buffer` itself. |
| **Affects** | Every release that has these single-element insert paths. Reproduced on `develop` at 5d8bebb and on the C++11 working tree. |
| **Status** | Open |
| **Related** | [bug-space-optimized-aliasing-use-after-free.md](bug-space-optimized-aliasing-use-after-free.md): the same calls on `circular_buffer_space_optimized` can also read freed memory |

## Summary

`insert(pos, item)` and `rinsert(pos, item)` move existing elements along to make a gap, and
only then read `item` to fill it. If `item` is a reference to one of the elements that were
moved, the value written into the gap is whatever has been moved into `item`'s old slot
(the neighbouring element's value), not the value the caller passed. For elements with a
`noexcept` move, `item` may also have been left in a moved-from state.

`std::vector` and `std::deque` guarantee that `v.insert(pos, v[i])` inserts the value `v[i]`
had at the time of the call. Code ported from them, or generic code that inserts an element
of the same container, gets the wrong contents here, with no diagnostic.

## Reproduction

```cpp
#include <boost/circular_buffer.hpp>
#include <cassert>
#include <vector>

int main() {
    boost::circular_buffer<int> cb(5);
    for (int i = 1; i <= 4; ++i)
        cb.push_back(i);                  // 1 2 3 4
    cb.insert(cb.begin(), cb[1]);         // should insert a copy of 2

    std::vector<int> v{1, 2, 3, 4};
    v.insert(v.begin(), v[1]);            // 2 1 2 3 4

    // cb is 1 1 2 3 4: the inserted value is 1, not 2.
    assert(cb[0] == v[0]);                // fails
}
```

Results measured on `develop` HEAD and on the working tree; both behave the same:

| Call, on `1 2 3 4` (capacity 5 or more) | `circular_buffer` result | Correct result |
|---|---|---|
| `insert(begin(), cb[1])` | `1 1 2 3 4` | `2 1 2 3 4` |
| `rinsert(end(), cb[2])` | `1 2 3 4 4` | `1 2 3 4 3` |
| `insert(begin(), 2, cb[1])` | `2 2 1 2 3 4` | correct |
| `resize(6, cb[0])` | `1 2 3 4 1 1` | correct |

The `(pos, n, item)` overloads and `resize`/`rresize` are not affected on `circular_buffer`.
Their implementation reads `item` through a helper object before moving any elements.

On `circular_buffer_space_optimized`, the same calls can first trigger a reallocation, in
which case `item` points into freed memory; see the related bug.

## Root cause

`insert_item()` (around `base.hpp:2786`), reached from `insert(pos, const T&)` and
`insert(pos, T&&)`:

```cpp
template <class V>
iterator insert_item(const iterator& pos, V&& item) {
    pointer p = pos.m_it;
    ...
        while (src != p) {                       // shift [p, m_last) one place towards the end
            decrement(src);
            construct_or_replace(construct, dest, std::move_if_noexcept(*src));
            decrement(dest);
            ...
        }
        replace(p, std::forward<V>(item));       // item is read only now
    ...
}
```

`rinsert_impl()` (around `base.hpp:1898`) has the mirror-image loop, shifting
`[m_first, pos)` one place towards the front before
`replace(pos.m_it, std::forward<V>(item))`.

If `item` refers to an element in the shifted range, its slot has been overwritten by the
time `replace` reads it.

The bug predates the move to perfect forwarding. The old `insert_item<ValT>(pos, ValT item)`
with `ValT = const T&` had exactly the same order of operations.

### Variant: inserting into a full buffer

When the buffer is full, `insert` overwrites the front element and `rinsert` overwrites the
back element. A call such as `cb.insert(pos, cb.front())` on a full buffer can read the
element after it has been overwritten. The fix below covers this case too.

## Fix

For the `const T&` overload, make the copy before any element moves, but only when the copy
is needed. The two usual approaches, as found in standard library implementations:

1. **Always copy first:**

   ```cpp
   iterator insert(iterator pos, param_value_type item) {
       value_type tmp(item);
       return insert_impl(pos, std::move(tmp));
   }
   ```

   This is simple and obviously correct. It costs an extra copy plus a move on every
   `insert`/`rinsert` call, including the common case where `item` is not an element of the
   buffer. `insert` is linear in `std::distance(pos, end())` anyway, so the relative cost is
   small, but it is not zero for expensive-to-copy types.

2. **Copy only if `item` lies inside the live storage.** Compare
   `std::addressof(item)` against the buffer's storage, which is one or two contiguous
   pieces (`array_one()`/`array_two()`), using `std::less<const value_type*>` so the
   comparison is well-defined across unrelated objects. Copy only when it is inside.
   libstdc++ and libc++ use variants of this in `vector::insert`. It needs care with fancy
   pointers; use `boost::to_address`.

Option 1 is recommended unless profiling shows a problem. It also makes the full-buffer
variant correct without extra reasoning.

For the `T&&` overload, the standard containers don't promise anything when the argument
is an rvalue reference to one of their own elements, so leaving it alone is acceptable.

The same fix in the space-optimized wrappers, applied together with the related bug's fix,
removes both problems at once there.

## Tests to add

These go in `test/common.ipp`, for both containers:

- `insert(begin(), cb[1])`, `insert(begin() + 1, cb.back())`, `rinsert(end(), cb[1])`,
  `rinsert(end() - 1, cb.front())` on a partly filled buffer. Compare against `std::vector`
  or `std::deque` doing the same operation.
- The same calls on a full buffer, including passing the element that will be overwritten
  (`insert(pos, cb.front())`, `rinsert(pos, cb.back())`).
- Use `std::string` as well as `int`. With `std::string`, a moved-from source becomes empty,
  which makes wrong results obvious.
- Regression checks: `insert(pos, n, cb[i])` and `resize(n, cb[i])` already work, and must
  keep working.
