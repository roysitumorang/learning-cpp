# Best practices checklist

## Every project

- [ ] Compile with `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`
- [ ] Run the tests under ASan + UBSan, and separately under TSan
- [ ] Use `clangd` in the editor, `clang-format` on save and `clang-tidy` in CI
- [ ] Pin the C++ standard and the compiler version

## Safety

- [ ] Initialize every variable
- [ ] No `new` or `delete`: values first, then containers, then `make_unique`
- [ ] Follow the rule of zero
- [ ] Every returned or stored view, reference and pointer has a known, longer-living owner
- [ ] No pointers or references into a `vector` across `push_back`
- [ ] Lambdas that are stored or sent to a thread do not capture by `&`
- [ ] Everything that can be `const` is `const`
- [ ] Single-argument constructors are `explicit`, and overriding methods say `override`
- [ ] Base classes have a virtual destructor
- [ ] Mixed signed and unsigned comparisons use `std::cmp_less`

## API design

- [ ] Read-only parameters: small types by value, others by `const&`, text as `string_view`, sequences as
      `span<const T>`
- [ ] Parameters that will be stored: by value, then `std::move`
- [ ] Failures are visible in the type (`optional`, `expected`) and marked `[[nodiscard]]`
- [ ] Hot functions append to a buffer that the caller owns

## Low allocation

- [ ] `reserve` whenever the size is known or can be estimated
- [ ] Buffers live outside the loop and are `clear()`ed, not recreated
- [ ] `const auto&` in range-for loops
- [ ] String-keyed maps use a transparent hash
- [ ] `from_chars` and `to_chars` on hot paths
- [ ] Templates instead of `std::function` on hot paths
- [ ] Move constructors are `noexcept`
- [ ] An arena for objects that die together
- [ ] A test fails when the allocation count goes up

## High performance

- [ ] Profile first, then change one thing at a time
- [ ] Measure the release build, and make sure the result is used
- [ ] Contiguous storage of values, not pointers
- [ ] Struct members ordered from large to small
- [ ] Hot loops accumulate in local variables
- [ ] Per-thread data, merged at the end, with no shared cache lines
- [ ] The simple version is kept as a test for the fast one

## When not to bother

Most code is not hot. There, choose the clearest version. The habits that cost nothing (`const auto&`,
`reserve`, `string_view` parameters, moving) are worth having everywhere. Arenas, custom hash tables and
structs of arrays are for places that a profiler has pointed out.
