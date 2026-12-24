# 21. Helping the CPU

**Run:** `./build/release/ch21_cpu` · **Code:** [cpu.cpp](cpu.cpp)

After allocations and cache misses, the next level is the instructions themselves. The C++ compiler
optimizes far more aggressively than Go's, which favors fast builds. Your job is mostly to **stay out of
its way**.

## 1. Accumulate in a local variable

```cpp
[[gnu::noinline]] void sum_through_pointer(std::span<const int> v, int* out) {
    *out = 0;
    for (int x : v) *out += x;
}
```

`out` might point into `v`, so the compiler must store the total on every step. With a local variable, it
can use a register and SIMD instructions, which handle several numbers at a time:

```text
accumulate through a pointer            46668.3 ns/op
accumulate in a local                    8607.0 ns/op
```

Five times faster. This applies to class members too: copy `total_` into a local before a hot loop.

## 2. Floating point

```text
one running total                       69731.4 ns/op
eight lanes                              8785.4 ns/op
```

Floating-point addition gives different rounding in a different order, so the compiler may not reorder it.
Keeping eight separate sums gives it permission. The flag `-ffast-math` does this everywhere, but also
breaks NaN and infinity checks, so prefer changing the loop.

## 3. Let calls be inlined

```text
qsort (function pointer)             10941229.0 ns/op
std::sort (inlined lambda)            4898726.0 ns/op
```

`qsort` calls the comparison through a pointer. `std::sort` is a template that knows the exact lambda, so
the comparison is built into the loop. The algorithms differ as well, but inlining is a large part of it.

## 4. Predictable branches

The CPU guesses which way each branch goes. A wrong guess costs roughly 15 to 20 cycles. One hundred
thousand virtual calls on the same objects:

```text
types in random order                 1104242.0 ns/op
grouped by type                        159274.3 ns/op
```

Seven times faster, only because the CPU can now predict the target. So virtual calls are not slow as
such. **Unpredictable** ones are. Group work by type, or keep one vector per type.

`[[likely]]` and `[[unlikely]]` help the compiler lay out code. Use them only for clear cases such as error
paths.

## 5. Build flags

| Flag | Effect | Advice |
|---|---|---|
| `-O2` | Standard optimization | A solid default |
| `-O3` | More inlining and vectorization | CMake's `Release`. Measure against `-O2` |
| `-march=native` | Use every instruction of this CPU | Only if you run on the same type of machine |
| `-march=x86-64-v3` | Assume AVX2 | Good for known servers |
| `-flto` | Optimize across `.cpp` files | Usually a small gain, slower builds |
| `-fprofile-use` | Optimize from a recorded run (PGO) | Worth it for branch-heavy programs |

In CMake, turn on LTO with `set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)`. PGO works like Go's, in two
builds: `-fprofile-generate`, run a realistic load, then `-fprofile-use`.

## 6. Look at what the compiler did

- `-fopt-info-vec-missed` (GCC) explains why a loop was not vectorized.
- [Compiler Explorer](https://godbolt.org) shows the assembly next to your code.

## Order of work

Algorithm, then allocations, then memory layout, then this chapter. A better algorithm beats all of the
above, and SIMD cannot rescue a loop that waits for memory.

## Exercises

1. Add `-march=native` and compare the float sums.
2. Rewrite the virtual example with `std::variant` and measure the random order.
