# 09. Error handling

**Run:** `./build/release/ch09_errors` · **Code:** [errors.cpp](errors.cpp)

| Situation | Go | C++ |
|---|---|---|
| May be absent | `v, ok` | `std::optional<T>` |
| May fail, and the caller should handle it | `v, err` | `std::expected<T, E>` (C++23) |
| Failure that travels up many levels | `return fmt.Errorf(...)` at each level | exception |
| Programmer error | `panic` | `assert` |

## `expected`: the familiar style

```cpp
    const auto port = parse_port(text.substr(colon + 1));
    if (!port) return std::unexpected(port.error());
    return Address{std::string(text.substr(0, colon)), *port};
```

It holds **either** a value **or** an error, never both. That is an improvement on `(T, error)`, where
nothing stops you from returning two values that contradict each other. The value and error are
stored inline, so there is no allocation.

Steps can be chained. Each one runs only if the previous one succeeded:

```cpp
    const auto next_port = parse_port("8080").transform([](std::uint16_t p) { return p + 1; });
```

`*port` on an error is undefined behavior. Check first, or call `port.value()`, which throws.

## Exceptions

`throw` leaves every function until a matching `catch`, running destructors on the way. That is why
RAII matters so much: cleanup is automatic.

```cpp
    try {
        (void)require({{"HOST", "db"}}, "PORT");
    } catch (const ConfigError& e) {  // catch by const reference
        println("caught: {}", e.what());
        caught = true;
    }
```

They differ from `panic` in intent: they are a normal way to report failure in C++, and the standard
library uses them. A constructor has no return value, so throwing is how it reports failure.

**Cost:** code that does not throw runs at nearly full speed. An actual throw is slow, around a
microsecond or more, and it usually allocates. So exceptions suit rare failures (a missing config
file) and not expected ones (a user typed a bad number).

`noexcept` promises that a function does not throw. If it does anyway, the program terminates.

## Parsing without allocation or exceptions

`std::from_chars` is the closest thing to `strconv.Atoi`. It works directly on a view, reports errors
by return value, and never allocates. Check two things: `ec` for errors, and that it consumed the
whole input. Otherwise `"80abc"` parses as 80.

## Best practices

- Pick one style per layer. A common split is `expected` for parsing and I/O results and exceptions
  for "cannot continue".
- Never let an exception leave a destructor or a thread's function: both terminate the program.
- Use an `enum class` for errors on hot paths. A `std::string` message allocates.
- Never ignore a result: `[[nodiscard]]` plus `-Wall` makes the compiler check.

## Exercises

1. Change `ParseError` into a struct that also records the position of the bad character.
2. Write `parse_ports("80,443,8080")` that returns `expected<vector<uint16_t>, ParseError>`.
