# 20. Allocators

**Run:** `./build/release/ch20_allocators` · **Code:** [arena.hpp](arena.hpp),
[allocators.cpp](allocators.cpp)

Chapter 19 removed allocations. This one makes the remaining ones cheap. Go gives you one allocator and
`sync.Pool`. In C++, you can choose the allocator per container.

## Arena: allocate by adding

Many programs work in phases: handle a request, render a frame, compile a file. Everything created in one
phase dies together. So why free each object separately?

```text
arena:  [node][node][string....][node]|------ free ------|
                                      ^ next allocation: move this mark
```

Allocation adds to a number. Freeing everything resets it to zero. [arena.hpp](arena.hpp) does it in about
30 lines, and the example builds a 511-node tree with no heap allocation at all.

Two limits: you cannot free one object, and our arena accepts only types without a destructor, because it
never calls them.

## `std::pmr`: arenas for standard containers

You do not have to write your own. `std::pmr` containers take a *memory resource* at run time:

```cpp
        std::pmr::monotonic_buffer_resource mem(stack.data(), stack.size(),
                                                std::pmr::null_memory_resource());
        CHECK(handle_request(&mem) == 50);
```

`mem` hands out pieces of a stack buffer. When the buffer is full, it asks the resource given as third
argument. `null_memory_resource` refuses, which proves that nothing reached the heap. In production, leave
that argument out so that it falls back to the heap.

One simulated request, with a map of 50 strings and a vector of copies:

```text
default heap                             5745.3 ns/op      11400 B/op      151 allocs/op
monotonic arena on the stack             2558.4 ns/op          0 B/op        0 allocs/op
pool resource                            5067.6 ns/op          0 B/op        0 allocs/op
```

| Resource | Use for |
|---|---|
| `monotonic_buffer_resource` | Phases: build, use, drop everything |
| `unsynchronized_pool_resource` | Many objects of similar sizes, created and freed repeatedly, one thread |
| `synchronized_pool_resource` | The same, with several threads |

The pool barely beat the normal heap here. The system allocator is good at this pattern, so measure before
adding one.

**Traps:**

- Containers must not outlive their resource.
- Use `std::pmr::string` *inside* a `std::pmr::map`. A plain `std::string` would still use the heap.
- Copying a pmr container gives the copy the **default** resource, not the original's.

## Object pool

For objects that are expensive to create or large, such as connections and buffers, keep a fixed set:

```cpp
            auto conn = pool.try_get();
            conn->fd = i;
```

`conn` is a `unique_ptr` whose deleter returns the object to the pool, so nobody can forget. Unlike
`sync.Pool`, the garbage collector never empties it, and when it runs out you get null. That gives you
a hard memory limit.

## Before writing any of this

Try replacing the global allocator. It takes no code changes and often helps multithreaded programs:

```bash
LD_PRELOAD=/usr/lib/x86_64-linux-gnu/libmimalloc.so ./your_program   # or jemalloc, tcmalloc
```

## Which one do I need?

1. Can the allocation be avoided (chapter 19)? Do that first.
2. Do many objects die together? Use an arena.
3. Is one kind of object reused constantly? Use a pool.
4. None of these? The default allocator is fine.

## Exercises

1. Make `Arena` allocate another block when it is full, instead of throwing.
2. Add a thread-safe `Pool`. How much does the lock cost?
