# Bug: debug mode calls `memset` with a null pointer

| | |
|---|---|
| **Component** | `boost/circular_buffer/debug.hpp`: `cb_details::do_fill_uninitialized_memory()`; called from `base.hpp: allocate()` |
| **Severity** | Low: undefined behaviour by the letter of the standard, harmless on mainstream implementations. Breaks UBSan runs. |
| **Affects** | Debug mode only (`BOOST_CB_ENABLE_DEBUG=1`). Present since the debug fill was introduced (fc1d341, 2013). Reproduced on `develop` at 5d8bebb and on the C++11 working tree. |
| **Status** | Open |

## Summary

In debug mode, newly allocated storage is filled with `0xcc` so that uninitialized elements
are easy to spot. When the requested capacity is 0, `allocate()` returns a null pointer and
still calls `memset(nullptr, 0xcc, 0)`.

Passing a null pointer to `memset` is undefined behaviour even when the size is 0.
UndefinedBehaviorSanitizer reports it, so anyone running their tests with
`-fsanitize=undefined` and `BOOST_CB_ENABLE_DEBUG=1` gets a failure from inside the library.
The library's own test suite trips over it.

## Reproduction

```cpp
#define BOOST_CB_ENABLE_DEBUG 1
#include <boost/circular_buffer.hpp>

int main() {
    boost::circular_buffer<int> cb(0);
}
```

```
$ g++ -std=c++11 -fsanitize=undefined repro.cpp && ./a.out
include/boost/circular_buffer/debug.hpp:34:16: runtime error: null pointer passed as argument 1, which is declared to never be null
```

Measured triggers, with debug mode on:

| Code | UBSan reports |
|---|---|
| `circular_buffer<int> cb;` (default constructor, no allocation) | 0 |
| `circular_buffer<int> cb(0);` | 1 |
| `circular_buffer<int> cb(4); cb.set_capacity(0);` | 1 |
| `circular_buffer_space_optimized<int> cb(10);` (starts with internal capacity 0) | 1 |
| any of the above with debug mode off | 0 |

The space-optimized buffer hits this routinely, because it often starts with internal
capacity 0, and shrinking can reach 0 again.

## Root cause

`base.hpp`, `allocate()`:

```cpp
#if BOOST_CB_ENABLE_DEBUG
    pointer p = (n == 0) ? nullptr : alloc().allocate(n);
    cb_details::do_fill_uninitialized_memory(p, sizeof(value_type) * n);   // p may be null, n may be 0
    return p;
#else
```

`debug.hpp`:

```cpp
template <class T>
inline void do_fill_uninitialized_memory(T* data, std::size_t size_in_bytes) noexcept {
#if defined(__GNUC__) && __GNUC__ < 5
    // Avoid warning for calling memset with a constant size of zero
    if( size_in_bytes )
#endif
    std::memset(static_cast<void*>(data), UNINITIALIZED, size_in_bytes);
}
```

The `if (size_in_bytes)` guard already exists, but only for GCC older than 5, where it was
added in 5d8bebb to silence a warning. On every other compiler the call goes through with a
null pointer.

## Fix

Make the guard unconditional, and test the pointer instead of the size. That covers both
the original GCC 4.x warning and this bug:

```cpp
template <class T>
inline void do_fill_uninitialized_memory(T* data, std::size_t size_in_bytes) noexcept {
    if (data != nullptr)
        std::memset(static_cast<void*>(data), UNINITIALIZED, size_in_bytes);
}
```

Alternatively, guard on `size_in_bytes != 0`, or on both. A null `data` with a non-zero size
never happens, because `allocate()` returns null only for `n == 0`. Testing the pointer
states the actual precondition of `memset`.

Check that GCC 4.8/4.9 (still in the CI matrix) don't bring back the warning 5d8bebb fixed.
With a run-time check on `data` they shouldn't, since the size is no longer a constant zero
at the call.

The other overload, `do_fill_uninitialized_memory(T&, std::size_t)` for fancy pointers, does
nothing, so it is not affected.

## Tests to add

- Run the existing test suite under UBSan in CI with `BOOST_CB_ENABLE_DEBUG=1` and without
  `-fno-sanitize=nonnull-attribute`. Today that would fail in `base_test` and
  `space_optimized_test`.
- No new test code is needed: `circular_buffer<int> cb(0)` and the space-optimized tests
  already hit this path. It just needs a sanitizer build to observe it.
- Once fixed, remove `-fno-sanitize=nonnull-attribute` from any local or CI sanitizer
  commands that were added to work around this.
