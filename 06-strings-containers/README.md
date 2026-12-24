# 06. Strings and containers

**Run:** `./build/release/ch06_containers` · **Code:** [containers.cpp](containers.cpp)

## Which container?

| Go | C++ | Notes |
|---|---|---|
| `[]T` that you own | `std::vector<T>` | The default choice |
| `[]T` parameter | `std::span<const T>` | A view: pointer + length |
| `[4]T` | `std::array<T, 4>` | On the stack |
| `map[K]V` | `std::unordered_map<K, V>` | Hash table |
| no equivalent | `std::map<K, V>` | Sorted by key |
| `map[K]struct{}` | `std::unordered_set<K>` | |
| `string` | `std::string` | Mutable, owns its bytes |
| `string` parameter | `std::string_view` | A view: pointer + length |

When in doubt, use `std::vector`. For small collections, even searching through one is often faster
than a map, for reasons chapter 18 shows.

## Owners and views

This is the key idea of the chapter. A Go slice plays two roles: it can own data and look at data. C++
splits them:

- **Owners** (`string`, `vector`) hold the memory and free it.
- **Views** (`string_view`, `span`) only look. Creating one costs nothing and never allocates.

```cpp
std::string_view first_word(std::string_view s) { return s.substr(0, s.find(' ')); }
```

This accepts a `std::string`, a literal or part of another string, and copies nothing, just like
slicing a Go string. The difference is that the garbage collector keeps Go's bytes alive. Here,
**the owner must outlive the view**:

```cpp
// BUG: the temporary string dies at the end of this line
std::string_view bad = std::string("hello") + " world";
```

Simple rule: use views as **parameters**, and owners for **members and return values**, unless you
can say out loud who owns the data.

## `vector` in practice

| Go | C++ |
|---|---|
| `v = append(v, x)` | `v.push_back(x)` |
| `make([]int, 0, 100)` | `std::vector<int> v; v.reserve(100);` |
| `make([]int, 100)` | `std::vector<int> v(100);` |
| `len(v)`, `cap(v)` | `v.size()`, `v.capacity()` |
| `v[:0]` | `v.clear()` (keeps the capacity) |
| `v[1:3]` | `std::span(v).subspan(1, 2)` (start and **length**) |

`v[i]` is **not bounds-checked** in a normal build. `v.at(i)` throws. The `debug` preset checks both.

Watch out: `std::vector<int>(3, 0)` is three zeros, and `std::vector<int>{3, 0}` holds 3 and 0.

## Maps

`m[key]` **inserts** a default value when the key is missing, even if you only wanted to read. Read
with `find`, `contains` or `at`:

```cpp
    if (auto it = stock.find("apple"); it != stock.end()) it->second = 4;
```

Like Go's map, `unordered_map` has no useful order. Use `std::map` when you need one.

## Best practices

- Call `reserve` when you know the size.
- Prefer named algorithms (`std::ranges::sort`, `std::erase_if`) over hand-written loops.
- Do not store views in long-lived objects.
- Avoid `std::list`. Chapter 17 shows why.

## Exercises

1. Count word frequencies in a text with `unordered_map`, then print them sorted by count.
2. Write `trim(std::string_view)` that returns a view without leading and trailing spaces.
