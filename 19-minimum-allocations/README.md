# 19. Minimum allocations

**Run:** `./build/release/ch19_allocs` · **Code:** [allocs.cpp](allocs.cpp)

In Go you reduce allocations mainly to give the garbage collector less work. C++ has no collector, so why
care?

- Each `new`/`delete` pair takes tens of nanoseconds, and more when threads compete.
- Fresh memory is often cold, so the next access misses the cache.
- Occasional slow allocations cause latency spikes.

The example measures every technique below. This is its real output, in heap allocations before and after:

```text
short string instead of long                      1 -> 0
string_view parameter                             1 -> 0
split into views, no vector                       6 -> 0
reserve before filling (1000 items)              11 -> 1
reuse one buffer for 1000 messages             3000 -> 1
format into a stack buffer                        1 -> 0
map lookup by string_view                         1 -> 0
for (const auto& x) over 100 strings            100 -> 0
map loop: auto& instead of a wrong pair type    100 -> 0
template callable instead of std::function        1 -> 0
make_shared (object + counter together)           2 -> 1
```

## What allocates?

| Allocates | Does not |
|---|---|
| `std::string` over 15 characters (GCC) | short strings, `string_view`, literals |
| `vector`, on first use and when it grows | `std::array`, `span`, an empty `vector` |
| `map`, `list`, `set`: **every element** | |
| `unordered_map`: every element, plus the table | a flat hash table within its capacity |
| `make_unique`, `make_shared` | plain values, `optional`, `variant`, `expected` |
| `std::function` with large captures | lambdas, templates |
| Copying any container | moving one |

## The techniques

### 1. Look, don't copy

Take `std::string_view` rather than `const std::string&` for read-only text. Passing a long literal to
the second one builds a temporary string on the heap.

To split text, pass each piece to a callback instead of building a `vector<string>`:

```cpp
template <class F>
void split_each(std::string_view s, char sep, F&& on_field) {
    while (true) {
        const auto pos = s.find(sep);
        on_field(s.substr(0, pos));
        if (pos == std::string_view::npos) return;
        s.remove_prefix(pos + 1);
    }
}
```

### 2. Reserve

`v.reserve(n)` is `make([]T, 0, n)`. It also works for `string` and `unordered_map`. Do not call it inside
a loop with slowly growing sizes. That defeats the doubling strategy and makes growth quadratic.

### 3. Reuse buffers

`clear()` keeps the capacity, like `buf = buf[:0]`. Write functions that **append** to a buffer the
caller owns, in the style of `strconv.AppendInt`:

```cpp
void append_order(std::string& out, const Order& o) {
    std::format_to(std::back_inserter(out), "order={} item={} quantity={}", o.id, o.item,
                   o.quantity);
}
```

### 4. Use the stack for small results

`std::format_to_n` and `std::to_chars` write into a `std::array<char, 64>`. `format_to_n` never writes
past the size you give it.

### 5. Look up without building a key

Go optimizes `m[string(bytes)]` for you. In C++, you enable it once with a *transparent* hash:

```cpp
struct StringHash {
    using is_transparent = void;  // opts in to lookup by other types
    std::size_t operator()(std::string_view s) const noexcept {
        return std::hash<std::string_view>{}(s);
    }
};
using FastMap = std::unordered_map<std::string, int, StringHash, std::equal_to<>>;
```

For `std::map`, `std::map<std::string, int, std::less<>>` is enough.

### 6. Watch for hidden copies

- `for (auto x : v)` copies each element. Write `const auto&`.
- `for (const std::pair<std::string, int>& kv : map)` copies too, despite the `&`. The real element type
  is `pair<const std::string, int>`, so each one is converted. Use `const auto&`.
- `auto s = obj.name();` copies when `name()` returns a reference.
- A lambda that captures `[big]` copies `big`.

### 7. Choose flat containers

Node-based containers allocate per element. For small or rarely changed data, a sorted `vector` with
`std::ranges::lower_bound` is compact and quick. For large hash tables, libraries such as
`absl::flat_hash_map` store the elements in one array, and the capstone builds a small one.

### 8. Avoid type erasure on hot paths

`std::function` may allocate and adds an indirect call. A template parameter does neither.

## Fewer allocations is not automatically faster

This surprised us:

```text
render 1 order, new string                112.2 ns/op        118 B/op        3 allocs/op
render 1 order, reused buffer             158.2 ns/op          0 B/op        0 allocs/op
render 1 order, to_chars                   11.1 ns/op          0 B/op        0 allocs/op
```

The second version allocates nothing, yet it is the *slowest*, because GCC 13's `std::format` does more
work than three small, uncontended allocations. Removing both costs, with `to_chars` and plain appends,
is 10 times faster. **Count allocations to find candidates. Measure time to decide.**

## Keep it that way

Turn an allocation limit into a test, like `testing.AllocsPerRun`:

```cpp
    const auto allocs = lc::count_allocs([&] { (void)analyze_chunk(log); });
    lc::println("{} lines parsed with {} allocations", 50'000, allocs.count);
    CHECK(allocs.count <= 4);
```

## Exercises

1. Write `join(std::span<const std::string>, char sep)` with exactly one allocation.
2. Measure how many allocations 1000 insertions cost in `map`, `unordered_map` and a reserved
   `vector<pair>`.
