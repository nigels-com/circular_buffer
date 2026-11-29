# C++11 baseline: open issues and questions

This document lists what is still unresolved after moving Boost.CircularBuffer to a C++11
baseline. Each item gives its context, the options, and a recommendation where there is
one. It doesn't repeat what [c++11.md](c++11.md) describes, and it excludes the four
existing bugs, which have their own write-ups:

- [bug-space-optimized-aliasing-use-after-free.md](bug-space-optimized-aliasing-use-after-free.md)
- [bug-insert-aliasing-wrong-value.md](bug-insert-aliasing-wrong-value.md)
- [bug-throwing-move-only-relocation.md](bug-throwing-move-only-relocation.md)
- [bug-debug-memset-null-pointer.md](bug-debug-memset-null-pointer.md)

The items are grouped by the kind of answer they need:

1. [Decisions before release](#1-decisions-before-release)
2. [API follow-ups](#2-api-follow-ups)
3. [Correctness and conformance follow-ups](#3-correctness-and-conformance-follow-ups)
4. [Documentation](#4-documentation)
5. [Build, CI and test infrastructure](#5-build-ci-and-test-infrastructure)
6. [Code cleanup](#6-code-cleanup)
7. [Branches and merge order](#7-branches-and-merge-order)

---

## 1. Decisions before release

### 1.1 Hard `#error` now, or a deprecation release first?

C++03 builds currently stop with `#error`. Several Boost libraries released one version
that only warned in C++03 mode before dropping it.

- **Option A, hard error now:** simplest. Users get a clear message and stay on the previous
  release.
- **Option B, warn for one release:** use
  `BOOST_PRAGMA_MESSAGE("C++03 support is deprecated and will be removed in Boost 1.NN")`
  for one release. That release still has to compile as C++03, so it would be cut from the
  pre-C++11 code with only the message added.

**Questions:**

- Is there a Boost-wide policy or schedule for dropping C++03 that this library should
  follow?
- Which Boost release does this target?

**Recommendation:** option B if the release schedule allows; option A otherwise.

### 1.2 Accept that user specializations of Boost move traits are ignored?

See [c++11.md §4.2.1](c++11.md#421-specializations-of-boostis_nothrow_move_constructible-are-ignored).
Code that specializes `boost::is_nothrow_move_constructible<T>` instead of writing
`noexcept` is no longer recognized. This affects reallocation, `rotate`, `linearize` and
element shifting in `insert`, `rinsert`, `erase` and `rerase`, which now copy where they
used to move. Nothing fails to compile.

- **Option A, accept and document:** keeps the dependency reduction.
- **Option B, keep honouring the Boost traits:** use
  `boost::is_nothrow_move_constructible` and `boost::move_if_noexcept` in those paths. That
  brings back the Boost.TypeTraits and Boost.Move dependencies, the two largest of the
  three that were removed.

**Questions:**

- Are any known users relying on this idiom? A code search of the Boost superproject and of
  public code for `struct is_nothrow_move_constructible<` specializations would help.

**Recommendation:** option A, with a release note that tells users to mark their move
operations `noexcept`.

### 1.3 Accept the removal of indirect includes and CMake dependencies?

See [c++11.md §4.1.2–4.1.3](c++11.md#412-indirect-includes-are-gone). The library used to
bring in 152 Boost headers indirectly; it now brings in 22. CMake targets no longer get
Boost.Move, Boost.TypeTraits or Boost.ConceptCheck through `Boost::circular_buffer`.

Including what you use is the user's responsibility, and Boost libraries routinely drop
indirect includes. Still, this is the change most likely to break real code.

**Question:**

- Should the Boost superproject (or a few large known users) be test-built against the new
  headers before release, to estimate the fallout?

**Recommendation:** accept. Put the "which header provides what" table from the migration
guide in the release notes.

### 1.4 Visual Studio 2013 and older

Boost.Config reports no `noexcept` for MSVC 12.0, so the `#error` fires there. CI's oldest
MSVC is 14.0 (Visual Studio 2015).

**Question:**

- Is dropping Visual Studio 2013 acceptable? Most Boost libraries that require C++11 have
  already dropped it.

**Recommendation:** accept, and name it explicitly in the release notes.

### 1.5 `is_stateless` → `is_empty` in `swap()`

See [c++11.md §4.2.2](c++11.md#422-allocator-swap-uses-stdis_empty-instead-of-boostis_stateless).
The two differ only for an empty allocator with a non-trivial copy or destructor. Such
allocators are no longer swapped.

- **Option A, accept:** swapping two empty objects only matters if their copy, move or swap
  operations have side effects.
- **Option B, decide properly:** settle this as part of
  [§3.1 allocator propagation](#31-allocator-propagation-rules). There,
  `propagate_on_container_swap` should decide whether allocators are swapped at all.

**Recommendation:** option A for now; it gets revisited with §3.1.

---

## 2. API follow-ups

### 2.1 `std::initializer_list`: revisit the non-constructor overloads

Constructors and `operator=` taking an initializer list were rejected: they would silently
change the meaning of existing brace initialization such as `cb{100}`. See
[c++11.md §7](c++11.md#7-deliberately-not-done).

These overloads are **not** ambiguous and could be added safely:

- `assign(std::initializer_list<T>)`
- `assign(capacity_type, std::initializer_list<T>)`
- `insert(iterator, std::initializer_list<T>)`
- `rinsert(iterator, std::initializer_list<T>)`

**Questions:**

- Are these worth adding on their own? `cb.assign({1, 2, 3})` is a modest convenience. The
  missing constructor is what users would actually notice.
- Would a named factory function sidestep the constructor problem? For example
  `boost::make_circular_buffer<int>({1, 2, 3})`, or a tag-type constructor such as
  `circular_buffer(from_list_t, std::initializer_list<T>)`. Neither would be idiomatic.

### 2.2 `emplace_back`/`emplace_front` return type

They return `void`. C++17's `std` containers return a reference to the new element. With
capacity 0 nothing is inserted, so there is no element to return a reference to.

- **Option A, keep `void`:** current behaviour.
- **Option B, return `reference` when capacity > 0:** but then capacity 0 has no valid
  result. It would have to be a precondition (asserted in debug mode) or undefined.
- **Option C, return an iterator:** return `iterator`, with `end()` meaning nothing was
  inserted. This is consistent with `insert`'s return type, but unlike the standard
  `emplace_back`.

Changing the return type later is a breaking change, because code may depend on the type.
So this should be settled **before the first release that ships `emplace_*`**.

**Recommendation:** keep `void` unless there is demand. Document why.

### 2.3 Positional emplace: `emplace(pos, args...)` and `remplace(pos, args...)`

Only `emplace_back` and `emplace_front` exist. The standard containers also have
`emplace(const_iterator, Args&&...)`. The mirrored `rinsert` would suggest an `remplace`
too.

**Questions:**

- Is there demand?
- How would aliasing and exception safety be handled? Positional insertion has the aliasing
  problem described in [bug-insert-aliasing-wrong-value.md](bug-insert-aliasing-wrong-value.md).
  A positional emplace would build a temporary and then shift elements, the same as the
  recommended fix there.

**Recommendation:** fix the insert aliasing bug first. A positional emplace can then reuse
the same structure.

### 2.4 `crbegin()` and `crend()`

`cbegin()` and `cend()` exist (added in Boost 1.74); the reverse versions don't. Adding
them is trivial, with no compatibility risk.

**Recommendation:** add both, to both containers, with tests.

### 2.5 `emplace` element requirements

When the buffer is full, `emplace_*` constructs a temporary and move-assigns it. The element
type therefore needs a move assignment (or a copy assignment) even for `emplace`. That
surprises people who expect `emplace` to need only the constructor. A non-movable type
fails with an error from inside `replace()`.

**Questions:**

- Should the requirements be stated in the Doxygen comments? For example: "`T` must be
  MoveInsertable and EmplaceConstructible from `Args...`, and MoveAssignable".
- Should a `static_assert` give a clear message, or is the template error acceptable?

### 2.6 `BOOST_CB_DEFAULT_ALLOCATOR`

This macro is now always `std::allocator<T>`. It appears in `circular_buffer_fwd.hpp` as the
default template argument, and user code could be using it.

**Question:**

- Keep it indefinitely, or deprecate it? It costs nothing to keep.

**Recommendation:** keep it, and document it as equivalent to `std::allocator<T>`.

### 2.7 `param_value_type` and `rvalue_type`

These public type names exist because of C++03: "the best way to pass a value" and "the
emulated rvalue type". In C++11 they are always `const value_type&` and `value_type&&`.

**Question:**

- Keep them as part of the public API, or mark them deprecated in the documentation?
  Removing them would break code that names them.

**Recommendation:** keep them; optionally add a documentation note.

---

## 3. Correctness and conformance follow-ups

### 3.1 Allocator propagation rules

The containers never check the C++11 allocator propagation settings:

- `propagate_on_container_copy_assignment`
- `propagate_on_container_move_assignment`
- `propagate_on_container_swap`
- `select_on_container_copy_construction`

What happens today:

- move assignment and `swap()` always swap the allocators
- copy assignment keeps the left-hand side's allocator
- the copy constructor copies the source's allocator

For `std::allocator` and other stateless allocators nothing would change. For stateful
allocators (pools, arenas, Boost.Interprocess, `std::pmr::polymorphic_allocator`) the
behaviour differs from the standard containers. With `polymorphic_allocator` in particular,
which never propagates, assigning one buffer to another currently takes over the other
buffer's memory resource, which the standard containers never do.

**Questions:**

- Is conformance the goal? It changes behaviour for stateful-allocator users, so it needs a
  release note and probably a major-version label.
- How should `swap()` handle unequal allocators that don't propagate? The standard says
  that is undefined behaviour, which leaves the choice open: assert in debug mode, or swap
  anyway as today.

**Recommendation:** do it as a separate change with dedicated tests, covering
`polymorphic_allocator` and a counting stateful allocator.

### 3.2 `noexcept` on move assignment and `swap`

Move assignment and `swap()` are unconditionally `noexcept`. Once §3.1 is fixed:

- When the allocator doesn't propagate on move assignment and isn't always equal, the
  standard requires moving element by element, which can throw. The `noexcept` should then
  be conditional, like `std::vector`'s:
  `noexcept(allocator_traits::propagate_on_container_move_assignment::value || allocator_traits::is_always_equal::value)`.
  `is_always_equal` is C++17; `boost::allocator_is_always_equal` from Boost.Core can supply
  it.
- `swap()` can stay `noexcept`, as in the standard. Unequal, non-propagating allocators are
  undefined behaviour there anyway.

This depends on §3.1, and should be done together with it.

### 3.3 Template parameter requirements in the documentation

The documentation (and the `\par Type Requirements` Doxygen block on `circular_buffer`) says
`T` must be Assignable and CopyConstructible, linking to the SGI STL concepts.

Since move support was added, move-only types work with many operations. The tests use
`noncopyable_movable_*` types. The documented requirements are therefore too strict.
Requirements actually vary by operation, as they do for the standard containers.

**Question:**

- Rewrite in terms of the C++11 named requirements (CopyInsertable, MoveInsertable,
  EmplaceConstructible, MoveAssignable, ...), listing them per operation, or as the
  standard does, per member?

**Recommendation:** at minimum, stop saying copyability is required for everything, and
replace the SGI links. A full per-operation listing could come later.

---

## 4. Documentation

### 4.1 Release notes

These belong in `doc/circular_buffer.qbk`, on top of the doc-cleanup commit (1f5fa17). They
should cover:

- the C++11 requirement and the dropped dependencies
- `emplace_back`/`emplace_front`
- the compatibility items: indirect includes, CMake dependencies, Boost trait
  specializations, VS2013

The bug fixes need their own entries once they land.

### 4.2 Text that still describes C++03 mechanisms

`doc/circular_buffer.qbk`, "Exceptions of move_if_noexcept(T&)", still describes Boost.Move
and the Boost type traits. It should describe `std::move_if_noexcept` and the `std::` traits.

There is also the question of how much `c++11.md` belongs in the user documentation. The
migration guide is useful to users; the maintainer notes are not.

**Questions:**

- Turn the migration guide into a Quickbook section, and keep the rest of `c++11.md` as a
  repository-only document?
- Should these Markdown files live in `doc/` at all? Nothing builds or links them.

### 4.3 Doxygen settings

The Doxygen `PREDEFINED` list in `doc/jamfile.v2` mapped `BOOST_NOEXCEPT`,
`BOOST_RV_REF` and similar macros for the reference docs. On the doc-cleanup branch,
`BOOST_NOEXCEPT` and `BOOST_NOEXCEPT_IF` were added. Now that the headers use `noexcept`
and `&&` directly, most of these mappings do nothing.

**Questions:**

- Prune `PREDEFINED` down to what the headers still use. That is mainly
  `BOOST_CXX14_CONSTEXPR`, which should be mapped to `constexpr` or to nothing.
- Has the reference documentation been built since the change? It hasn't been verified
  here, because the toolchain isn't installed. Check:
  - how `using` aliases render; Doxygen handles them, but the reference has never been
    checked with them
  - that variadic `emplace_*` signatures render readably
  - that `noexcept` appears in the reference signatures

### 4.4 `CLAUDE.md`

It still describes the C++03 conventions and the old dependency list. Replace them with
[c++11.md §6](c++11.md#6-notes-for-maintainers). That file is on `master`, not `develop`;
see [§7](#7-branches-and-merge-order).

### 4.5 Examples still use Boost.Thread, Boost.Bind and Boost.Timer

`circular_buffer_bound_example.cpp` and `bounded_buffer_comparison.cpp` use
`boost::mutex`, `boost::condition`, `boost::bind` with global placeholders (which now
prints a deprecation message), and `boost::timer`. With C++11 they could use
`std::mutex`, `std::condition_variable`, lambdas and `std::chrono`. That would remove the
examples' dependency on compiled Boost libraries, which currently stops the bound example
from being linked and run in a plain build.

**Questions:**

- The bound example is shown in the documentation. Is showing standard-library threading
  preferable for readers today? Very likely yes.
- `test/bounded_buffer_comparison.cpp` is a near-copy of
  `example/bounded_buffer_comparison.cpp`. Keep both, or have the test build the example?

**Recommendation:** modernize both, as a separate change. Then drop `<library>/boost/thread`
and `<library>/boost/timer` from `example/jamfile.v2` and `test/Jamfile.v2`.

---

## 5. Build, CI and test infrastructure

### 5.1 Older toolchains in CI were not tested locally

The work was verified with gcc 15 and a current clang only. CI still covers gcc 4.8 and
4.9, older clang versions, and MSVC 14.0 and later. Points to watch when CI first runs:

- **libstdc++ 4.8/4.9 gaps:** for example `std::is_trivially_*` traits, which aren't used,
  and `std::is_nothrow_default_constructible`, which the tests use and which 4.8 does have.
- **MSVC 14.0 noexcept detection:** how well it handles `noexcept` on defaulted functions and
  on `= default` iterator assignment.
- **`BOOST_CXX14_CONSTEXPR`** on `capacity_control`'s constructor, on compilers with
  partial C++14 support.

### 5.2 b2 and CMake integration tests not run locally

The b2 test run, `test/cmake_install_test` and `test/cmake_subdir_test` were not run.
`cmake_subdir_test` now expects the indirect dependency `static_assert` (from Boost.Core)
in place of `preprocessor`. If Boost.Core's dependencies differ in the target Boost version,
the list must match what `boostdep --brief circular_buffer` prints there.

**Recommendation:** regenerate the dependency lists with `boostdep` rather than editing
them by hand.

### 5.3 Add sanitizer jobs to CI

The aliasing bugs only showed up under AddressSanitizer: with `int`, and often with
`std::string`, the freed memory still holds the old value. A CI job building the tests
with `-fsanitize=address,undefined` in both debug modes would have caught them years ago.
Until the memset bug is fixed, that job needs `-fno-sanitize=nonnull-attribute`.

**Recommendation:** add one Linux job with ASan and UBSan, debug on and off.

### 5.4 Test warnings

The test suite produces warnings that pre-date this work:

- `-Wself-assign-overloaded`, from deliberate self-assignment tests
- `-Wunused-parameter` in `common.ipp`
- clang `-Wdeprecated-copy` on `const_iterator` (see §7.2)

**Question:**

- Should CI compile with `-Werror`? If so, the deliberate self-assignment needs a
  suppression or a rewrite (for example, assigning through a reference).

### 5.5 Test allocator's fancy pointer

`my_allocator`'s pointer types in `test/common.ipp` accept `nullptr` only by converting it
to `void*` and then using their `void*` constructor. A stricter test would give them
explicit `std::nullptr_t` constructors and comparisons (NullablePointer). Even better, a
second test allocator could provide **only** what NullablePointer requires, so the tests
would catch any code that relies on extra conversions.

### 5.6 `emplace_test_copies.cpp` origin

`test/emplace_test_copies.cpp` came from the `nigels/emplace` branch. It carries the
original contributor's copyright notice and the Boost Software License header, both kept.
`boost::lexical_cast` was replaced with `std::to_string`.

**Question:**

- Should the original contributor be credited in the commit message or the release notes,
  along with the original `emplace` pull request if there is one?

---

## 6. Code cleanup

### 6.1 `BOOST_CB_IS_CONVERTIBLE`

This internal macro is now a thin wrapper around `static_assert`. It's used at 7 call sites
and undefined at the end of `circular_buffer.hpp`. Writing the `static_assert` out at each
call site would remove one of the reasons the sub-headers can't be included on their own.

### 6.2 Sub-headers are not self-contained

`base.hpp` and `space_optimized.hpp` can't be included on their own. They depend on
`BOOST_CB_ASSERT`, `BOOST_CB_IS_CONVERTIBLE`, and on `debug.hpp`/`details.hpp` being included
first by `circular_buffer.hpp`. This was a separate user report and is unchanged by the C++11
work.

**Recommendation:** fix it as its own change: each sub-header includes what it needs and
defines its macros. §6.1 makes that easier.

### 6.3 `cb_details::iterator` and `-Wdeprecated-copy`

clang warns that `const_iterator`'s implicit copy constructor is deprecated because the
class declares a copy assignment. A fix exists on another branch (commit 0547720). It adds
a templated converting constructor and a defaulted copy constructor. With C++11 as the
baseline, that fix no longer needs any C++03 fallback. See §7.

### 6.4 Leftover compiler-specific pragmas

- `#if defined(_MSC_VER) #pragma once` appears in every header. With include guards it is
  only a minor speed-up. Harmless.
- `details.hpp` disables MSVC warning C4913, a comma-operator warning triggered by some old
  Boost headers. It may no longer be needed now that far fewer Boost headers are included.

**Recommendation:** leave the `#pragma once` lines. Check in CI whether C4913 still occurs,
then decide.

### 6.5 `boost::allocator_*` versus `std::allocator_traits`

The library still uses Boost.Core's `allocator_access` instead of `std::allocator_traits`.
That's reasonable: Boost.Core is a dependency anyway (for `empty_value`, `to_address` and
`lightweight_test`), and `allocator_access` copes with allocators that don't follow the C++11
requirements completely.

**Recommendation:** no action needed. Recorded so it isn't proposed again without that
context.

### 6.6 `std::deque` for single-pass input ranges

Assigning or constructing from a single-pass input iterator range first copies it into a
temporary `std::deque`, because the length isn't known in advance. This has nothing to do
with C++11, but the `<deque>` include is one of the heavier ones left.

**Question:**

- Is it worth avoiding? For example, insert one element at a time and grow the storage
  geometrically. Probably not; it affects only single-pass input iterators.

### 6.7 `constexpr` beyond C++11

Only `capacity_control` got `constexpr`. If the baseline moves to C++14 or C++17 later,
more could follow with `BOOST_CXX14_CONSTEXPR`/`BOOST_CXX17_CONSTEXPR`, for example
`size()`, `empty()`, `capacity()` and iterator arithmetic. But the containers allocate at
run time, so the benefit is small until C++20 allows allocation in `constexpr` code.

**Recommendation:** no action now.

---

## 7. Branches and merge order

Several pieces of related work sit on different branches:

| Work | Where |
|---|---|
| clang-format config and reformatted headers, tests, examples | `nigels/clang-format`; `.clang-format` committed on the master line (07232ac, d7cbd8a, 4f6ca9c, 69860fe) |
| doc cleanup (release notes up to 1.91, Trac removal, Doxygen settings) | 1f5fa17 |
| `CLAUDE.md` | `master` (e785b7d, c28b6d0) |
| `-Wdeprecated-copy` fix for `const_iterator` | 0547720 |
| original `emplace_*` | `nigels/emplace` (replaced by this work) |
| C++11 baseline, `nullptr`, `= delete`, `using`, `constexpr`, `emplace` | working tree on `develop` |

### 7.1 Order relative to the reformat

The reformat and the C++11 change touch nearly every line of the same files, so they will
conflict heavily in either order. The cheapest order is:

1. Land the C++11 change.
2. Re-run clang-format over the result as a new formatting-only commit.

Don't rebase the existing reformat commits. Their effect can be reproduced by running the
tool again.

**Question:**

- `.clang-format` sets `Standard: c++03`, which keeps `> >` in nested templates. With C++11
  as the baseline, should this become `Standard: c++11`, letting clang-format write `>>`?
  The C++11 change already introduced one `>>`, in `emplace_test_copies.cpp`.

### 7.2 `-Wdeprecated-copy` fix (0547720)

This fix predates the C++11 change. Rebase it on top. It then needs no C++03 fallback, and
it should be checked against the `= default` assignment that the C++11 change made
unconditional.

### 7.3 `nigels/emplace`

The C++11 work replaces this branch: a different implementation for a full buffer, plus its
tests. Close it once the C++11 change lands. If it came from an outside pull request, say
so on the pull request, and credit the contributor (§5.6).

### 7.4 Doc cleanup (1f5fa17) and `CLAUDE.md`

The release notes and the `move_if_noexcept` text (§4.1–4.2) should be written on top of
1f5fa17. The `CLAUDE.md` update (§4.4) depends on `CLAUDE.md` reaching the branch where the
C++11 change lands.

**Question:**

- Should `CLAUDE.md` go into `develop` at all, or stay local?
