# 22. Capstone: a fast log analyzer

This puts the course together. The program reads an access log and reports the busiest paths:

```text
2026-12-24T11:26:07Z GET /api/v1/resource/321 200 18231 99743
<timestamp> <method> <path> <status> <bytes> <latency_us>
```

There are three versions, and all three print the same report:

- [naive.hpp](naive.hpp): direct, readable C++
- [fast.hpp](fast.hpp): the version tuned with Part 4
- [go/main.go](go/main.go): allocation-aware Go, for comparison

## Run it

```bash
cmake --build --preset release
./build/release/ch22_gen access.log 5000000     # about 300 MB
./build/release/ch22_naive access.log
./build/release/ch22_fast access.log 1          # 1 thread
./build/release/ch22_fast access.log            # all cores
(cd 22-capstone/go && go run . ../../access.log)
```

## Results

5 million lines, 299 MB, on the 2-core machine from chapter 17. Typical of three runs, with the file
already in the page cache:

| Version | Time | Heap allocations |
|---|---|---|
| Naive C++ | 2750 ms | 34,981,356 |
| Go 1.27, one goroutine | 660 ms | 1,020 |
| Fast C++, 1 thread | 480 ms | 509 |
| Fast C++, 2 threads | 210 ms | 515 |

**Careful Go beats careless C++ by a factor of four.** C++ gives you control, not speed. The
comparison with Go is not strict either: the Go version reads through a buffer, while the C++ one maps the
file, and Go could use several goroutines too.

## What changed, step by step

| Naive | Fast | Chapter |
|---|---|---|
| `getline` copies each line | `mmap`, and views into the file | [7](../07-raii-ownership/), [6](../06-strings-containers/) |
| `split` builds a `vector<string>` | `take_field` returns `string_view`s | [19](../19-minimum-allocations/) |
| `stoul`, exceptions on bad input | `from_chars`, returns `false` | [9](../09-error-handling/) |
| `std::map<std::string, Stats>` | flat hash table in one array | [18](../18-memory-cache/) |
| one thread | one table per thread, merged at the end | [13](../13-concurrency/) |

The remaining 509 allocations do not depend on the number of lines. Most are the 500 path names copied into
the final report.

## Things to notice in the code

- **Lifetimes.** The hash table's keys point into the mapped file. That is safe because `MappedFile`
  outlives the analysis, and the report copies the names before the file is unmapped. A comment on
  `PathTable` says so.
- **No locks.** Each thread fills a local `Partial` and stores it once, when it is done. That avoids false
  sharing too.
- **Clean cuts.** A chunk always ends at a line break, so no line is split between threads.
- **RAII.** `MappedFile` unmaps the file even if an exception is thrown.
- **Tested against the naive version.** [test.cpp](test.cpp) compares both on random logs, with several
  thread counts, and fails if parsing starts to allocate per line. A slow, obvious version is an excellent
  test for a fast, clever one.

## Simplifications

- If another process shortens the file while it is mapped, the program crashes with `SIGBUS`. For files
  that change, read them into a buffer.
- `mapped_file.hpp` is for Linux and macOS.
- The two versions could disagree on odd numbers such as `12abc`, which `stoul` accepts and `from_chars`
  plus our length check rejects.

## Exercises

1. Profile `ch22_fast` with `perf`. What is the largest cost now?
2. Add a p99 latency per path. How do you do it without storing every value? (Hint: histogram buckets.)
3. Make the Go version parallel and compare again.
4. Replace `PathTable` with the transparent `unordered_map` of chapter 19. How much do you lose?
