# 14. Coroutines

**Run:** `./build/release/ch14_coroutines` · **Code:** [coroutines.cpp](coroutines.cpp),
[generator.hpp](generator.hpp)

## Not goroutines

The names mislead. A goroutine is an independent task that the runtime schedules. A C++ coroutine is
**a function that can pause and be resumed by its caller**. There is no scheduler and no parallelism
unless a library adds them.

| | Goroutine | C++ coroutine |
|---|---|---|
| Runs by itself | yes | no, someone must resume it |
| Own stack | yes | no, only a small saved frame |
| Can pause inside a nested normal call | yes | no, only in its own body |
| Closest Go relative | | `iter.Seq` with `yield` |

## Generators

The most useful form for everyday code:

```cpp
Generator<std::uint64_t> fibonacci() {
    std::uint64_t a = 0, b = 1;
    while (true) {
        co_yield a;  // pause here and hand `a` to the caller
        a = std::exchange(b, a + b);
    }
}
```

An infinite loop is fine, because it only advances when the caller asks for the next value. Breaking out
of the loop destroys the generator, which frees its frame.

A function becomes a coroutine as soon as it uses `co_yield`, `co_await` or `co_return`. The return
type decides how it behaves. With GCC 14+, use `std::generator` instead of our `Generator`.

## What it costs

The paused state lives in a **frame** that is normally heap-allocated: one allocation per call, not
per value. The compiler can sometimes remove it, but do not count on that. Splitting text with the
example's generator costs one allocation in total. A callback, as in chapter 19, costs none.

## `co_await` and asynchronous I/O

`co_await` lets asynchronous code read like blocking Go code:

```cpp
// Sketch, using a library such as Asio
awaitable<void> serve(tcp::socket socket) {
    std::array<char, 4096> buf;
    while (true) {
        auto n = co_await socket.async_read_some(buffer(buf), use_awaitable);
        co_await async_write(socket, buffer(buf, n), use_awaitable);
    }
}
```

The standard library has no event loop, so in practice you need a library. Asio is the usual choice.

## The main trap

Parameters taken by reference are **not** copied into the frame. If the caller passed a temporary, it
is gone after the first pause. Take parameters by value. Even `string_view` by value only copies the
view, so the text must outlive the generator.

## Best practices

- Use generators to simplify complicated iteration, such as tree walks and parsers.
- Keep them out of the innermost hot loops, where a plain loop or callback is cheaper.
- Do not write your own async framework to begin with. Use a library.

## Exercises

1. Write `Generator<int> range(int from, int to, int step)`.
2. Write a generator that walks a binary tree in order, using an explicit stack.
