# 17. Measuring

**Run:** `./build/release/ch17_measuring` · **Code:** [measuring.cpp](measuring.cpp),
[../common/bench.hpp](../common/bench.hpp)

Performance work without measurements is guessing. Go gives you `testing.B`, `-benchmem` and `pprof`
in the box. This chapter sets up the C++ equivalents.

> All numbers in Part 4 come from one shared 2-core cloud machine (Xeon, 2.1 GHz, GCC 13.3, `-O3`).
> Timings vary between runs by 20% or more. Look at the ratios, and run the code on your own machine.

## Trap 1: the compiler deletes your benchmark

```text
result ignored (meaningless!)               0.0 ns/op
result kept                               890.9 ns/op
```

Both sum 10,000 integers. In the first, nobody uses the sum, so the optimizer removed the entire loop.
The fix is to pretend that something reads the result:

```cpp
template <class T>
inline void do_not_optimize(const T& value) {
    asm volatile("" : : "r,m"(value) : "memory");
}
```

**A result near 0 ns, or one that seems too good, usually means the work is gone.**

The optimizer can also *change* the work. While writing chapter 18, we compared walking a grid by rows
and by columns, and both took the same time. GCC had swapped the loops of the slow version.

## Trap 2: measuring a debug build

Unoptimized C++ can be 10 times slower or more, because every small library function becomes a real
call. Only measure the `release` preset.

## Trap 3: believing big-O alone

Summing 10,000 integers is O(n) either way:

```text
std::vector                              1564.4 ns/op
std::list                               17870.9 ns/op
```

The list is about 11 times slower here. Each step must wait for the previous node to load, and the
compiler cannot process several elements at once. Chapter 18 explains this. It is why `vector` is the
default container.

## Growing versus reserving

```text
push_back                                1034.0 ns/op       8188 B/op       11 allocs/op
reserve + push_back                       775.9 ns/op       4000 B/op        1 allocs/op
```

## Finding the slow part: `perf`

A profiler comes before a benchmark. It tells you *what* to optimize.

```bash
# Build with optimization and symbols
cmake -B build/profile -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/profile

perf record -g ./build/profile/ch22_naive access.log
perf report                                        # like `go tool pprof`, top functions
perf stat -d ./build/profile/ch22_naive access.log # cycles, cache misses, branch misses
```

| Go | C++ on Linux |
|---|---|
| `pprof` CPU profile | `perf record`, with [Hotspot](https://github.com/KDAB/hotspot) for flame graphs |
| `pprof` heap profile | `heaptrack` |
| `-benchmem` | Google Benchmark, or our `bench.hpp` |
| `go build -gcflags=-S` | [Compiler Explorer](https://godbolt.org) |

## A method that works

1. Decide on a goal: "parse 1 GB per second", not "make it fast".
2. Profile a realistic run and pick the largest item.
3. Write a benchmark for that piece.
4. Change **one** thing, and measure again.
5. Keep the change only if it helped enough to justify the extra complexity.

## Exercises

1. Add a benchmark that builds a `std::unordered_map` of 1000 ints with and without `reserve`.
2. Run `ch17_measuring` from the `debug` preset and compare.
