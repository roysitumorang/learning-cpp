# 15. Compile-time programming

**Run:** `./build/release/ch15_constexpr` · **Code:** [constexpr.cpp](constexpr.cpp)

Go evaluates simple constants at compile time. For more, you use `go generate`. In C++, the compiler
runs **ordinary functions** while building.

## `constexpr` functions

```cpp
constexpr auto kCrcTable = make_crc_table();  // stored in the binary, no startup cost
```

`make_crc_table` is a normal loop. Because its result is stored in a `constexpr` variable, it runs
during compilation. The program starts with a finished table: no `init()`, no `sync.Once`, no lock.

The same function also works at run time with ordinary arguments, so there is nothing to duplicate.

| Keyword | Meaning |
|---|---|
| `constexpr` variable | must be computed at compile time |
| `constexpr` function | *can* run at compile time |
| `consteval` function | *must* run at compile time |
| `constinit` variable | initialized at compile time, but may change later |

## `static_assert`: tests that cannot be skipped

```cpp
static_assert(crc32("123456789") == 0xCBF43926U);  // unit test at compile time
```

If it is wrong, the program does not build. This is also a good way to protect assumptions such as
`static_assert(sizeof(Header) == 16);`.

A bonus: undefined behavior is not allowed during compile-time evaluation. A `static_assert` test that
reads out of bounds is a compile error rather than a silent bug.

## `if constexpr`

Only the chosen branch is compiled for each type:

```cpp
    if constexpr (std::is_same_v<T, bool>) {
        return v ? "true" : "false";
    } else if constexpr (std::is_arithmetic_v<T>) {
        return std::to_string(v);  // would not compile for a string
```

It works like a type switch inside a generic function, with no cost at run time.

## Configuration as types

`ShardedIndex<16>` turns the shard count into a compile-time constant. The compiler rejects a value that
is not a power of two and replaces the slow `%` with a fast `&`.

## Best practices

- Use `constexpr` for constants. `#define` ignores types and scopes.
- Precompute lookup tables, but measure: a table that falls out of the cache can lose to arithmetic.
- Do not overdo it. Heavy compile-time work slows every build.

## Exercises

1. Build a table of the squares of 0 to 99 at compile time, and verify it with `static_assert`.
2. Write a `constexpr` FNV-1a hash and use it to `switch` on a string.
