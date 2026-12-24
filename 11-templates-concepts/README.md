# 11. Templates and concepts

**Run:** `./build/release/ch11_templates` · **Code:** [templates.cpp](templates.cpp)

| Go | C++ |
|---|---|
| `func Max[T cmp.Ordered](a, b T) T` | `template <std::totally_ordered T> T max_of(T a, T b)` |
| `type Ring[T any] struct` | `template <class T> class Ring` |
| type set `~int \| ~int64` | concept, such as `std::integral` |

The big difference is how they compile. Go may share one compiled body among several types, using
dictionaries. C++ always generates **a separate function for each type**. That makes the code as fast
as a hand-written version, and costs build time and binary size.

## Function templates

```cpp
constexpr auto add(std::integral auto a, std::integral auto b) { return a + b; }
```

`std::integral auto` is the short form: "any type that satisfies this concept". Constrain your
templates. Without a constraint, a wrong type produces an error deep inside the body instead of one
clear line at the call.

## Values as parameters

Templates accept values too, which Go generics cannot do:

```cpp
template <class T, std::size_t N>
    requires std::default_initializable<T>
class RingBuffer {
```

`RingBuffer<int, 8>` knows its capacity at compile time, so all its storage lives inside the object.
It never touches the heap. This is a favorite trick in low-latency code.

## Forwarding references

```cpp
    template <class U>
        requires std::assignable_from<T&, U&&>
    bool push(U&& value) {
```

`U&&` with a *deduced* `U` accepts anything, and `std::forward<U>(value)` passes it on as it came:
copied if the caller kept it, moved if the caller gave it away. The standard library's `emplace_back`
works like this. You will read it often and write it rarely.

## Variadic templates

`template <class... Ts>` takes any number of types, and `(values + ... + 0)` expands to
`v1 + v2 + v3 + 0`. This is how `std::format` checks its arguments at compile time, where Go's
`...any` allocates and checks at run time.

## Best practices

- Start with a normal function. Make it a template when a second type really appears.
- Constrain with standard concepts first: `std::integral`, `std::invocable`, `std::ranges::range`.
- Put template definitions in headers (chapter 1 explains why).
- To limit code size, move the parts that do not depend on `T` into an ordinary function.

## Exercises

1. Add `peek()` to `RingBuffer`, returning a pointer to the oldest item, or null.
2. Write `map_values(vector<T>, F)` that returns a vector of whatever type `F` returns
   (`std::invoke_result_t` helps).
