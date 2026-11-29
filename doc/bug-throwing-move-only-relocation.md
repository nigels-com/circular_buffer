# Bug: reallocation does not compile for move-only types whose move constructor is not `noexcept`

| | |
|---|---|
| **Component** | `boost/circular_buffer/details.hpp`: `cb_details::uninitialized_move_if_noexcept()` |
| **Severity** | Medium: valid code fails to compile. No run-time misbehaviour. |
| **Affects** | Every release since move support was added in Boost 1.55. Reproduced on `develop` at 5d8bebb and on the C++11 working tree. |
| **Status** | Open |

## Summary

When the internal storage is reallocated, the library moves elements to the new storage
only if their move constructor is `noexcept`; otherwise it copies them. A type that **can't
be copied** and whose move constructor **may throw** therefore can't be relocated at all,
and the code fails to compile.

`std::vector` handles this case by moving anyway, because there is no alternative.
`std::move_if_noexcept` is defined to move in exactly this case. The library's own helper
deviates from it.

Types affected: move-only types that don't mark their move constructor `noexcept`. In
practice that means older or third-party move-only types, wrappers around them, and types
whose implicitly declared move constructor isn't `noexcept` because a member's isn't.

## Reproduction

```cpp
#include <boost/circular_buffer.hpp>
#include <vector>

struct M {
    M() {}
    M(M&&) {}                       // may throw (not noexcept)
    M& operator=(M&&) { return *this; }
    M(const M&) = delete;           // move-only
    M& operator=(const M&) = delete;
};

int main() {
    std::vector<M> v;
    v.push_back(M());
    v.reserve(10);                  // compiles: std::vector moves

    boost::circular_buffer<M> cb(2);
    cb.push_back(M());              // compiles
    cb.set_capacity(4);             // error: use of deleted function 'M::M(const M&)'
}
```

Which operations compile, measured with gcc 15 in C++11 mode:

| Code | Result |
|---|---|
| `circular_buffer<M>`: construct, `push_back`, `emplace_back`, `pop_front` | compiles |
| `circular_buffer<M>::set_capacity(n)` | **does not compile** |
| `circular_buffer<M>::rset_capacity(n)` | **does not compile** |
| `circular_buffer_space_optimized<M>::push_back(M())` | **does not compile** |
| `circular_buffer_space_optimized<M>::emplace_back()` | **does not compile** |
| `std::vector<M>`: `push_back`, `reserve` | compiles |

For `circular_buffer_space_optimized`, nearly every operation that adds or removes elements
can resize its storage (`check_low_capacity()` and `check_high_capacity()` both call
`set_capacity()`). So the container is effectively unusable with such types.

The error is reported deep inside the library (`new_allocator.h` or `allocator_access.hpp`:
"use of deleted function ... copy constructor"). That doesn't point users at the real cause.

## Root cause

`details.hpp`, around line 445:

```cpp
template<class InputIterator, class ForwardIterator, class Alloc>
ForwardIterator uninitialized_move_if_noexcept(InputIterator first, InputIterator last, ForwardIterator dest, Alloc& a) {
    typedef typename std::is_nothrow_move_constructible<typename Alloc::value_type>::type tag_t;
    return uninitialized_move_if_noexcept_impl(first, last, dest, a, tag_t());
}
```

- `true_type`: the elements are moved.
- `false_type`: `uninitialized_copy` is used, which requires a copy constructor.

The decision only looks at `is_nothrow_move_constructible`. `std::move_if_noexcept`, which
the library already uses elsewhere (`linearize`, `rotate`, and element shifting in
`insert`/`erase`), moves when the move constructor is `noexcept` **or the type can't be
copied**.

Before the C++11 work the helper used `boost::is_nothrow_move_constructible`, with the same
result.

## Fix

Use the same rule as `std::move_if_noexcept`:

```cpp
template<class InputIterator, class ForwardIterator, class Alloc>
ForwardIterator uninitialized_move_if_noexcept(InputIterator first, InputIterator last, ForwardIterator dest, Alloc& a) {
    using value_type = typename Alloc::value_type;
    using tag_t = std::integral_constant<bool,
        std::is_nothrow_move_constructible<value_type>::value || !std::is_copy_constructible<value_type>::value>;
    return uninitialized_move_if_noexcept_impl(first, last, dest, a, tag_t());
}
```

`std::is_copy_constructible` is available in every supported standard library, including
libstdc++ 4.8.

### Consequences

- **Existing code is unaffected.** The rule only changes for types that are not copy
  constructible, and for those the old code didn't compile.
- **Exception safety for these types becomes basic instead of strong.** If a move
  constructor throws part-way through `set_capacity`, the elements already moved are lost
  from the old storage. That is the same trade-off `std::vector` makes, and the only
  alternative is not supporting these types. `set_capacity`'s `\throws`/Exception Safety
  documentation should mention it, for example: "Basic if `T` is not copy constructible and
  its move constructor may throw."
- The helper's name finally matches its behaviour.

## Tests to add

- `test/base_test.cpp` currently has `emplace_move_only_throwing_move_test`, limited to
  `circular_buffer` with capacity 1 to avoid this bug. Once fixed, move it to
  `test/common.ipp` so it also runs for `circular_buffer_space_optimized`. Grow the buffer
  through several reallocations and check values and the `is_moved()` state.
- Add `set_capacity` and `rset_capacity` (growing and shrinking) with
  `noncopyable_movable_except_t`.
- An exception test: a move-only type whose move constructor throws on the Nth call. Check
  that `set_capacity` propagates the exception and leaves the buffer destructible and
  consistent (basic guarantee).
