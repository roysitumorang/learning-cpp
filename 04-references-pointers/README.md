# 04. References and pointers

**Run:** `./build/release/ch04_pointers` · **Code:** [pointers.cpp](pointers.cpp)

This chapter and chapter 7 matter most. Take your time here.

## Assignment copies the whole thing

```cpp
    std::vector<int> v{1, 2, 3};
    auto w = v;
    w[0] = 99;
    CHECK(v[0] == 1);
```

In Go, `w := v` copies a slice header, and both slices share one array. In C++, `w` is a complete,
independent copy. That is safer, since you get no surprise aliasing, but it can be expensive. When you
do not want a copy, you say so with a reference.

## Three ways to refer to an object

| | Can be null? | Can point elsewhere later? | Use for |
|---|---|---|---|
| `T&` | no | no | "the caller's object" |
| `const T&` | no | no | "look, don't touch" |
| `T*` | yes | yes | "maybe an object" |

A reference is used like the object itself: `u.age`, with no `*` or `->`. A pointer needs `p->age`.
(Go lets you write `p.age` for both.)

By convention, in modern C++ a raw pointer or reference means **"I use this, I do not own it"**.
Chapter 7 covers owners.

## Stack and heap: you decide

```cpp
    std::array<int, 4> on_stack{};             // stack, freed at the closing brace
    auto on_heap = std::make_unique<User>(a);  // heap, freed when on_heap is destroyed
```

Go's compiler decides through escape analysis. C++ does exactly what you write: a local variable is
on the stack, always. That makes performance predictable, and it creates the classic bug.

## Dangling: the bug Go does not have

This is fine in Go, because `n` escapes to the heap:

```go
func f() *int { n := 42; return &n }
```

The same code in C++ returns the address of a dead variable:

```cpp
// BUG
int* f() { int n = 42; return &n; }
```

The other common forms:

```cpp
// BUG: push_back may move the elements to a bigger array
int& first = v[0];
v.push_back(4);
use(first);

// BUG: the lambda outlives the variable it refers to
std::function<int()> make() { int n = 1; return [&n] { return n; }; }
```

In Go, the old array stays alive as long as something points to it. In C++, it is freed right away.

**The question to ask of every reference, pointer or view: does the thing it refers to live longer
than it does?** Passing references *down* into a function call is nearly always safe. *Storing* or
*returning* them needs thought.

## Best practices

- Values first, references for parameters, and pointers only where "nothing" is a valid answer.
- Across `push_back`, keep an index instead of a pointer.
- Clear or limit the scope of a pointer once its target is gone.
- Run the `debug` preset often. AddressSanitizer catches most of these at run time.

## Exercises

1. Write the `push_back` bug above and run it in both presets. Compare what you see.
2. Print `&v[0]` while pushing 20 elements into a vector. When does the address change?
