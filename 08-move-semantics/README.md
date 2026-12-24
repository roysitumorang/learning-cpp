# 08. Move semantics

**Run:** `./build/release/ch08_move` · **Code:** [move.cpp](move.cpp)

Copies are deep, so handing over a big vector could be slow. Moving solves this: **take the source's
pointer and leave the source empty.**

```text
copy:  [ptr|len] ──> data          move:  [ptr|len] ──> data
       [ptr|len] ──> data (new!)          [null|0 ]      (same data, new owner)
```

A Go slice assignment looks similar, except that in Go both variables remain usable and share the
array. After a C++ move there is still exactly one owner.

## Using it

`std::move` does not move anything. It is a cast that says "you may take this one's contents". The
receiver's **move constructor** does the work:

```cpp
    Buffer(Buffer&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)), size_(std::exchange(other.size_, 0)) {}
```

`Buffer&&` binds to temporaries and to things you passed through `std::move`. The measured result for
a 1 KB buffer is one allocation to copy and none to move.

After a move, the source is valid but its value is unspecified. Assign to it or let it be
destroyed, and do nothing else with it.

## Returning by value is free

```cpp
Buffer make_buffer() {
    Buffer b(1024);
    return b;  // do not write std::move here: the compiler builds b in the caller's storage
}
```

The compiler usually removes the copy *and* the move. Writing `return std::move(b);` prevents that
optimization.

## Sink parameters

When a function will **store** its argument, take it by value and move it into place:

```cpp
    explicit Session(std::string token) : token_(std::move(token)) {}
```

One constructor then serves both callers: `Session s(token)` copies, and `Session s(std::move(token))`
does not allocate.

## The rule of zero, or five

- **Zero (the default):** use members that manage themselves and write nothing.
- **Five:** if you must write a destructor, also decide on copy construction, copy assignment, move
  construction and move assignment. `Buffer` shows how. The compiler does not generate moves for a
  class with a hand-written destructor, so such a class silently copies.

## Two silent performance bugs

**1. A missing `noexcept`.** When a vector grows, it moves elements only if their move constructor
promises not to throw. Otherwise it copies them. Growing a vector of 100 strings-with-a-wrapper took:

| Move constructor | Allocations |
|---|---|
| `noexcept` | 1 |
| not `noexcept` | 101 |

**2. Moving from `const`.** A `const` object cannot be emptied, so `std::move` on it falls back to a
copy without an error. Do not mark a local variable `const` if you plan to move it away.

## Best practices

- Follow the rule of zero. When you cannot, mark move operations `noexcept`.
- Do not use `std::move` on a `return` of a local variable.
- Move only at the *last* use of a variable. clang-tidy's `bugprone-use-after-move` checks this.

## Exercises

1. Remove `Buffer`'s move constructor. Which `CHECK` fails, and why does the code still compile?
2. Push strings into a vector with and without `std::move`, and count allocations for each.
