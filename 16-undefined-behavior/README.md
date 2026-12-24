# 16. Undefined behavior

**Run:** `./build/debug/ch16_bugs use-after-free` · **Code:** [bugs.cpp](bugs.cpp)

In Go, a mistake such as a bad index stops the program with a panic. In C++ many mistakes are
**undefined behavior** (UB): the language places no requirement on what happens next. It may crash,
print garbage, or appear to work until you change compilers.

It is worse than "random results". The optimizer *assumes* UB never happens and may remove code based on
that, including the check you wrote to protect yourself.

## See it for yourself

[bugs.cpp](bugs.cpp) contains six deliberate bugs. In our **release** build, none of them crashed:

| Bug | Go | C++ release build | Caught by |
|---|---|---|---|
| `use-after-free` | impossible | printed garbage | AddressSanitizer |
| `invalidated-reference` | impossible | printed garbage | AddressSanitizer |
| `dangling-view` | impossible | printed partly broken text | AddressSanitizer |
| `out-of-bounds` | panic | printed 0 | AddressSanitizer |
| `signed-overflow` | wraps | printed -2147483648 | UBSan |
| `data-race` | possible | printed the **correct** answer | ThreadSanitizer |

The last row is the scary one. The race looked fine, and only the tool knew. Your results may differ,
which is the point.

```bash
cmake --preset debug && cmake --build --preset debug
./build/debug/ch16_bugs dangling-view

cmake --preset tsan && cmake --build --preset tsan
./build/tsan/ch16_bugs data-race
```

The report shows where the bad access happened, where the memory was freed and where it was allocated.
Read it from the top, and look for the first line that names your own file.

## The tools

| Tool | Finds | Slowdown (typical) |
|---|---|---|
| AddressSanitizer | use after free, out of bounds, leaks | about 2x |
| UBSan | overflow, bad shifts, null access | small |
| ThreadSanitizer | data races | 5 to 15x |
| Valgrind | uninitialized reads, without recompiling | 10 to 50x |
| clang-tidy | suspicious code, without running it | |

AddressSanitizer and ThreadSanitizer cannot be combined, so they have separate presets. Like Go's race
detector, they find only bugs in code that **actually runs**, so they are as good as your tests.

They work on real code too. While this tutorial was being written, UBSan caught an overflow in the
benchmark of chapter 21: a sum of 100,000 results no longer fit in an `int`.

## Best practices

- Develop with the `debug` preset, and run your tests under both sanitizer presets in CI.
- Prefer constructs that cannot go wrong: range-for over indexes, `unique_ptr` over `new`,
  `std::array` over C arrays.
- Fuzz every parser of outside data (`clang++ -fsanitize=fuzzer,address`).
- Never explain away a sanitizer report. False alarms are very rare.

## Exercises

1. Run each bug in the `debug` build and find the "freed by" line for the first three.
2. Fix `data_race` in two ways: with `std::atomic`, and with one counter per thread.
