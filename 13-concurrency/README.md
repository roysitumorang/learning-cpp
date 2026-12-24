# 13. Concurrency

**Run:** `./build/release/ch13_threads`, `./build/release/ch13_channel` ·
**Code:** [threads.cpp](threads.cpp), [channel.hpp](channel.hpp), [channel.cpp](channel.cpp)

## Threads are not goroutines

| | Goroutine | `std::jthread` |
|---|---|---|
| Scheduled by | the Go runtime | the operating system |
| Starting stack | a few KB, grows | typically 8 MB reserved (not all used) |
| Reasonable number | hundreds of thousands | about the number of CPU cores, up to a few hundred |
| Blocking I/O | cheap | holds a whole thread |

So the "one goroutine per request" style does not carry over. C++ servers use a **fixed pool of
threads**, plus an event loop for I/O (Asio is the common library).

## Translation table

| Go | C++ |
|---|---|
| `go f()` | `std::jthread t(f);` |
| `sync.WaitGroup` | let the `jthread`s go out of scope, or `std::latch` |
| `sync.Mutex` + `defer Unlock` | `std::mutex` + `std::scoped_lock` |
| `sync.RWMutex` | `std::shared_mutex` + `std::shared_lock` |
| `atomic.Int64` | `std::atomic<std::int64_t>` |
| `sync.Once` | a `static` local variable, or `std::call_once` |
| `context` cancellation | `std::stop_token` |
| `chan T` | not in the standard library; [channel.hpp](channel.hpp) builds one |
| `errgroup` | `std::async` and `future.get()` |

Prefer `jthread` over the older `std::thread`, which terminates the program if you forget to join it.

## Locks

```cpp
    void add(const std::string& key, int n) {
        std::scoped_lock lock(mu_);  // unlocks at the end of the scope: no defer needed
        values_[key] += n;
    }
```

`std::scoped_lock lock(a, b);` locks two mutexes without risk of deadlock between them.

A data race in C++ is **undefined behavior**, for every type. Go at least keeps word-sized values
intact. Run anything with threads under the `tsan` preset.

## A channel from scratch

[channel.hpp](channel.hpp) needs a mutex, two condition variables and a ring buffer. The central line:

```cpp
            not_empty_.wait(lock, [this] { return size_ > 0 || closed_; });
```

`wait` releases the lock while sleeping and takes it again on waking. The predicate is essential,
because a thread may wake up for no reason. The ring buffer is allocated once, so sending does not
allocate.

The example then runs the classic Go worker pool on top of it. There is no `select`, and an unbuffered
channel would need extra work. Often you do not need a channel at all.

## Performance advice

1. **Share nothing.** Give each thread its own data and merge at the end. The capstone does this and
   needs no locks.
2. **Reuse threads.** Creating one costs tens of microseconds. Keep a pool.
3. **Keep locked sections short.** Never allocate, log or do I/O while holding a lock if you can help
   it.
4. **`memory_order_relaxed`** suits plain counters. For everything else, use the default ordering
   until a profile says otherwise.
5. Watch for false sharing (chapter 18).

## Best practices

- Put the mutex next to the data it guards, both private, in one class.
- Declare data **before** the threads that use it. Destruction runs in reverse, so threads finish
  first.
- An exception that escapes a thread ends the program. `std::async` passes it to `get()` instead.

## Exercises

1. Add `try_send` to `Channel`, which returns false at once when full (`select` with `default`).
2. Remove the lock from `Counters::add` and run the `tsan` preset.
