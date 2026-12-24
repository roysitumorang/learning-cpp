# 03. Functions and control flow

**Run:** `./build/release/ch03_functions` · **Code:** [functions.cpp](functions.cpp)

## Passing parameters

Go passes everything by value, and you add a pointer to share. In C++, passing a `std::vector` by
value **copies every element**. This table covers nearly all cases:

| You want to | Write | Example |
|---|---|---|
| Read something small (numbers, pointers, views) | `T` | `int v`, `std::string_view s` |
| Read something big | `const T&` | `const std::vector<int>& v` |
| Change the caller's object | `T&` | `std::vector<int>& v` |
| Keep it (store it somewhere) | `T`, then `std::move` | chapter 8 |

"Small" means about 16 bytes that are trivially copyable.

`const T&` is a read-only alias. There is no copy, and the compiler stops you from modifying it.

## Returning several values

Return a small struct. Structured bindings unpack it like Go's multiple results:

```cpp
struct DivResult {
    int quotient;
    int remainder;
};

[[nodiscard]] DivResult divide(int a, int b) { return {.quotient = a / b, .remainder = a % b}; }
```

```cpp
    const auto [q, r] = divide(17, 5);
```

`[[nodiscard]]` warns when a caller drops the result. Put it on anything that returns an error.

## Loops

| Go | C++ |
|---|---|
| `for _, x := range v` | `for (const auto& x : v)` |
| modify through `v[i]` | `for (auto& x : v)` |
| `for i := range n` | `for (int i = 0; i < n; ++i)` |
| `for cond {}` | `while (cond) {}` |
| `if v, ok := m[k]; ok` | `if (auto it = m.find(k); it != m.end())` |

`for (auto x : v)` without the `&` copies each element. With strings, that can mean one allocation
per iteration.

## `switch` falls through

This is the opposite of Go. Without `break`, execution continues into the next case. When you want
that, say so:

```cpp
        case 3: ++hits; [[fallthrough]];  // says the fall-through is deliberate
```

`switch` works on integers and enums only, not on strings.

## What Go does not have

- **Overloading:** several functions with one name and different parameter types. The compiler picks.
- **Default arguments:** `int scale(int v, int factor = 10)`.

## Best practices

- Never return a reference or pointer to a local variable. Return by value: chapter 8 shows that
  this is cheap.
- Prefer a returned struct over output parameters, except for reusable buffers (chapter 19).
- If a function needs more than about four parameters, pass a struct and use designated initializers:
  `connect({.host = "db", .port = 5432})`.

## Exercises

1. Write `min_max(const std::vector<int>&)` that returns both values in a struct.
2. Change `read_big` to take its vector by value. Nothing breaks. Why is it still a bad idea?
