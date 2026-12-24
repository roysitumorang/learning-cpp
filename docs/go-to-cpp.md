# Go to C++ cheat sheet

## Syntax

| Go | C++ | Chapter |
|---|---|---|
| `x := 5` | `auto x = 5;` | [2](../02-types/) |
| `var x int` | `int x{};` | [2](../02-types/) |
| `const N = 5` | `constexpr int N = 5;` | [2](../02-types/) |
| `func f(a int) string` | `std::string f(int a)` | [3](../03-functions/) |
| `a, b := f()` | `auto [a, b] = f();` | [3](../03-functions/) |
| `for i, v := range s` | `for (const auto& v : s)` | [3](../03-functions/) |
| `nil` | `nullptr` | [4](../04-references-pointers/) |
| `p.field` through a pointer | `p->field` | [4](../04-references-pointers/) |
| `type T struct{}` | `struct T {};` | [5](../05-structs-classes/) |
| `NewT(...)` | constructor `T(...)` | [5](../05-structs-classes/) |
| `type E int` + `iota` | `enum class E { A, B };` | [2](../02-types/) |
| `x.(T)` | `dynamic_cast<T*>(x)`, `std::get_if<T>(&x)` | [10](../10-interfaces/) |
| `func(x int) int {...}` | `[](int x) { ... }` | [12](../12-lambdas-ranges/) |
| lowercase name | `private:`, or an unnamed namespace | [5](../05-structs-classes/) |

## Library

| Go | C++ |
|---|---|
| `[]T`, `[N]T` | `std::vector<T>`, `std::array<T, N>` |
| slice as a parameter | `std::span<const T>` |
| `string` as a parameter | `std::string_view` |
| `map[K]V` | `std::unordered_map<K, V>` |
| `append(s, x)` | `s.push_back(x)` |
| `append(s, other...)` | `s.insert(s.end(), other.begin(), other.end())` |
| `copy(dst, src)` | `std::ranges::copy(src, dst.begin())` |
| `slices.Sort`, `slices.SortFunc` | `std::ranges::sort(v)`, with a comparator or projection |
| `slices.BinarySearch` | `std::ranges::lower_bound` |
| `min`, `max` | `std::min`, `std::max`, `std::clamp` |
| `fmt.Sprintf("%d", x)` | `std::format("{}", x)` |
| `fmt.Println` | `std::println` (GCC 14+) |
| `strconv.Atoi` | `std::from_chars` |
| `strconv.AppendInt` | `std::to_chars` |
| `strings.HasPrefix`, `Contains` | `s.starts_with(p)`, `s.contains(p)` |
| `strings.Builder` | `std::string` with `+=` |
| `time.Now`, `time.Since` | `std::chrono::steady_clock::now()` |
| `math/rand` | `<random>`: `std::mt19937` |
| `os.Args` | `argc`, `argv` |
| `path/filepath` | `std::filesystem` |
| `sort.Interface`, `container/heap` | `std::priority_queue`, `std::ranges::push_heap` |

HTTP, JSON, logging and SQL are not in the standard library. Common choices: Boost.Beast or
cpp-httplib, nlohmann/json or simdjson, spdlog, and libpqxx or SQLite's C API.

## Memory and errors

| Go | C++ | Chapter |
|---|---|---|
| `defer f.Close()` | destructor (RAII) | [7](../07-raii-ownership/) |
| garbage collector | scopes, `unique_ptr`, `shared_ptr` | [7](../07-raii-ownership/) |
| `new(T)`, `&T{}` | a local `T`, or `std::make_unique<T>()` | [7](../07-raii-ownership/) |
| `w := v` shares the array | `auto w = v;` **copies**, `std::move(v)` transfers | [8](../08-move-semantics/) |
| `v, ok` | `std::optional<T>` | [9](../09-error-handling/) |
| `v, err` | `std::expected<T, E>` | [9](../09-error-handling/) |
| `buf = buf[:0]` | `buf.clear()` | [19](../19-minimum-allocations/) |
| `sync.Pool` | object pool, `std::pmr` | [20](../20-allocators/) |

## Concurrency

See the table in [chapter 13](../13-concurrency/).

## Same word, different meaning

| Word | In Go | In C++ |
|---|---|---|
| `const` | compile-time constant | cannot be changed after initialization |
| `static` | | file-private, one per class, or lives for the whole program, depending on context |
| `switch` | stops after each case | falls through |
| reference | loosely, slices and maps | `T&`, an alias for an object |
| coroutine / goroutine | scheduled task | pausable function |
| `int` | 64 bits on 64-bit machines | 32 bits |
