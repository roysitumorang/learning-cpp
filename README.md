# C++ for Go developers

A hands-on C++ course, from first program to low-allocation, high-performance code. Every idea
starts from the Go equivalent you already know, and every chapter has a program you can run.

- **Language level:** C++23, with a fallback wherever GCC 13 lacks a library feature
- **Tested on:** Linux with GCC 13.3, in release mode and under three sanitizers
- **Self-checking:** the examples contain assertions, so `ctest` tells you whether they all still work

## Quick start

```bash
# Ubuntu / Debian
sudo apt install g++ cmake ninja-build clangd clang-format clang-tidy

git clone https://github.com/roysitumorang/learning-cpp && cd learning-cpp

cmake --preset release            # configure (once)
cmake --build --preset release    # build everything
ctest --preset release            # run every example as a test

./build/release/ch01_hello        # run one example
```

You need GCC 13+ and CMake 3.25+. A recent Clang should work too, but it has not been fully tested.
Clang 18 with GCC's standard library cannot build chapter 9, which uses `std::expected`.

There are two more presets. Use `debug` while learning: it catches most memory mistakes.

| Preset | What it adds | Go equivalent |
|---|---|---|
| `release` | `-O3` | `go build` |
| `debug` | AddressSanitizer + UndefinedBehaviorSanitizer | the runtime checks Go always has |
| `tsan` | ThreadSanitizer | `go test -race` |

## Chapters

### Part 1: Basics
| | Chapter | You learn |
|---|---|---|
| 01 | [Toolchain](01-toolchain/) | Compiling, headers, CMake, editor setup |
| 02 | [Types and variables](02-types/) | Initialization, `auto`, `const`, integers, enums |
| 03 | [Functions and control flow](03-functions/) | Parameters, multiple results, loops, `switch` |
| 04 | [References and pointers](04-references-pointers/) | Copies, aliases, stack and heap, dangling |
| 05 | [Structs and classes](05-structs-classes/) | Constructors, destructors, `const` methods, operators |
| 06 | [Strings and containers](06-strings-containers/) | `string`, `vector`, maps, `string_view`, `span` |

### Part 2: Core C++
| | Chapter | You learn |
|---|---|---|
| 07 | [RAII and ownership](07-raii-ownership/) | Living without a garbage collector |
| 08 | [Move semantics](08-move-semantics/) | Transferring instead of copying |
| 09 | [Error handling](09-error-handling/) | `optional`, `expected`, exceptions |
| 10 | [Interfaces](10-interfaces/) | Virtual functions, concepts, `variant` |
| 11 | [Templates and concepts](11-templates-concepts/) | Generics |
| 12 | [Lambdas and ranges](12-lambdas-ranges/) | Closures, algorithms, lazy pipelines |

### Part 3: Advanced
| | Chapter | You learn |
|---|---|---|
| 13 | [Concurrency](13-concurrency/) | Threads, locks, atomics, building a channel |
| 14 | [Coroutines](14-coroutines/) | Generators, and why these are not goroutines |
| 15 | [Compile-time programming](15-compile-time/) | `constexpr`, lookup tables, `static_assert` |
| 16 | [Undefined behavior](16-undefined-behavior/) | The bugs Go does not have, and how to catch them |

### Part 4: High performance
| | Chapter | You learn |
|---|---|---|
| 17 | [Measuring](17-measuring/) | Benchmarks that do not lie, profiling |
| 18 | [Memory and cache](18-memory-cache/) | Layout, locality, false sharing |
| 19 | [**Minimum allocations**](19-minimum-allocations/) | Eleven techniques, each one measured |
| 20 | [Allocators](20-allocators/) | Arenas, pools, `std::pmr` |
| 21 | [Helping the CPU](21-cpu/) | Vectorization, inlining, branches, build flags |
| 22 | [**Capstone: log analyzer**](22-capstone/) | From 35 million allocations to about 500 |

### Reference
- [Go to C++ cheat sheet](docs/go-to-cpp.md)
- [Best practices checklist](docs/best-practices.md)

## How to study

1. Read the chapter's `README.md`, then open its `.cpp` file.
2. Run it, change something, and run it again. Break it on purpose in the `debug` preset.
3. Do the exercises at the end of the chapter.

**In a hurry?** Read 01, 04, 07, 08, 16 and 19. Those hold the ideas that Go does not prepare you
for. The rest you can look up as you go.

## The five biggest differences from Go

1. **Assignment copies everything.** `b = a` on a vector duplicates all its elements. Go copies
   only the slice header.
2. **There is no garbage collector, and you rarely free anything by hand either.** Objects clean up
   after themselves when their scope ends (chapter 7).
3. **There is no escape analysis.** Go moves a variable to the heap when you return its address. C++
   leaves it on the stack, and the pointer dangles.
4. **Mistakes may be silent.** An out-of-range index is not a guaranteed panic. The program may
   carry on with wrong data (chapter 16).
5. **You choose the cost.** Copy or move, stack or heap, virtual or inlined: Go decides these for
   you, and C++ makes you say it.

## Tools shared by the examples

| File | Purpose |
|---|---|
| [`common/check.hpp`](common/check.hpp) | `CHECK(...)`, an assertion that also runs in release builds |
| [`common/print.hpp`](common/print.hpp) | `println`, because `std::println` needs GCC 14 |
| [`common/alloc_counter.hpp`](common/alloc_counter.hpp) | Counts heap allocations, like `testing.AllocsPerRun` |
| [`common/bench.hpp`](common/bench.hpp) | Prints ns/op, B/op and allocs/op, like `go test -benchmem` |
