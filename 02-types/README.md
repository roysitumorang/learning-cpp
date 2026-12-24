# 02. Types and variables

**Run:** `./build/release/ch02_types` · **Code:** [types.cpp](types.cpp)

## Declaring variables

| Go | C++ |
|---|---|
| `var n int` (is 0) | `int n{};` (is 0). Plain `int n;` in a function is **garbage** |
| `n := 42` | `auto n = 42;` or `int n{42};` |
| `const N = 100` | `constexpr int N = 100;` |
| no equivalent | `const int limit = compute();` (fixed after initialization) |

**The first trap:** a local `int n;` is not zero. Reading it is undefined behavior. Always
initialize; `{}` gives you Go's zero value.

`auto` drops `const` and references, so it makes a **copy** by default:

```cpp
    const auto copy = count;  // independent copy
    auto& alias = count;      // another name for count
```

## Numbers

`int` is 32 bits on mainstream platforms (Go's `int` is 64 on 64-bit machines). When size matters,
use `std::int64_t`, `std::uint8_t` and friends from `<cstdint>`.

| | Go | C++ |
|---|---|---|
| `int` + `int64` | compile error | converts silently |
| Unsigned overflow | wraps | wraps |
| **Signed overflow** | wraps | **undefined behavior** |
| `-1 < uint(1)` | compile error | compares as unsigned, so it is **false** |

Implicit conversion is where Go developers get caught. Two defenses:

```cpp
    int truncated = static_cast<int>(pi);  // explicit, like int(pi) in Go
    // int bad{pi};                        // error: narrowing conversion
```

- Initialize with braces: `int x{value}` refuses to lose information.
- Compare mixed signs with `std::cmp_less` and its relatives, and heed `-Wextra`.

## Enums

`enum class` is a real type. Unlike constants made with `iota`, it does not turn into a number by
accident, and the compiler warns when a `switch` forgets a case:

```cpp
enum class Status : std::uint8_t { Pending, Active, Closed };
```

`: std::uint8_t` makes it one byte, which matters when you store millions of them.

## `const` and `constexpr`

- `const`: this value will not change after it is set. The value may come from run time.
- `constexpr`: the compiler can compute this. Chapter 15 goes much further.

Go has no read-only variables, so this habit is new: **make everything `const` until it needs to
change.** Readers then know which few variables to watch.

## Best practices

- Initialize every variable where you declare it.
- Use `auto` when the type is obvious or noisy, and spell it out when it informs the reader.
- Prefer signed integers for arithmetic. Use unsigned ones for bits, hashes and sizes.
- Give struct members default values, as `Config` does in the example.

## Exercises

1. Declare `int x;`, print it, and build with the `debug` preset. What does the compiler say?
2. Add a `Suspended` status without touching `to_string`. Where does the compiler complain?
