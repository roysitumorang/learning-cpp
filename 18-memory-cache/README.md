# 18. Memory and cache

**Run:** `./build/release/ch18_cache` · **Code:** [cache.cpp](cache.cpp)

A modern CPU can add numbers in a fraction of a nanosecond, but waits around 100 ns for main memory.
Caches hide that gap, so fast code is mostly code that **keeps the caches full of useful data**.

| Where the data is | Rough cost |
|---|---|
| L1 cache | 1 ns |
| L2 cache | 4 ns |
| L3 cache | 15 to 50 ns |
| Main memory | 100 ns |

Memory travels in **cache lines** of 64 bytes (128 on Apple silicon). Reading one byte loads all 64, and
the CPU guesses that you will want the next line too. Two rules follow: **keep data that is used
together close together, and walk through it in order.**

## Order of access

The same grid and the same number of additions:

```text
row by row                             613206.8 ns/op
column by column                     17899383.0 ns/op
```

About 29 times slower. By columns, each step lands on a different cache line. Note the storage too: one
flat `vector` with `grid[r * kSize + c]`, not a vector of vectors.

## Pointers cost more than they look

```text
vector<T>                              571275.0 ns/op
vector<unique_ptr<T>>                 4951356.0 ns/op
```

Nearly 9 times slower for one million objects. The pointed-to objects are scattered, so each one is
likely a cache miss. It is the same difference as `[]T` and `[]*T` in Go. **Store values, not
pointers, unless you have a reason.**

## Struct layout

The alignment rules match Go's. Order members from large to small:

| | Size |
|---|---|
| `Wasteful` (bool, int64, bool, int32, bool) | 32 bytes |
| `Compact` (the same fields, reordered) | 16 bytes |

Half the size means twice as many per cache line.

## Array of structs, or struct of arrays

A loop that updates `x` from `vx` needs 2 of a particle's 8 fields. With an array of structs, the other 6
are loaded and wasted. A struct of arrays keeps each field in its own vector:

```text
array of structs                      1298755.5 ns/op
struct of arrays                       324529.1 ns/op
```

Four times faster: less memory to load, and the compiler can update several elements per instruction. The
price is clumsier code, so do this only for hot loops over many elements that use few fields.

## False sharing

Two threads each update **their own** counter, but both counters sit on one cache line. The cores then
fight over that line. `alignas(64)` puts each counter on its own:

```text
same cache line                           150.9 ms
separate cache lines                       36.0 ms
```

This one varied a lot between our runs, from 1.3 to 4 times. Machines with more cores tend to show a
bigger gap.

## Best practices

- `std::vector` of values first. It is contiguous, and the CPU loves it.
- Split rarely used fields into a separate struct ("hot" and "cold" data).
- Use smaller types in big arrays: `std::uint32_t` indexes instead of 8-byte pointers.
- Let threads work on local variables and write the result once at the end.

## Exercises

1. Change the grid to `vector<vector<int>>` and measure both directions again.
2. Shrink `kSize` to 64. Why does the column penalty almost disappear?
