# 07. RAII and ownership

**Run:** `./build/release/ch07_raii` · **Code:** [raii.cpp](raii.cpp)

How does C++ manage without a garbage collector? With one rule: **every resource belongs to an
object, and the object's destructor releases it.** The awkward name is RAII, "resource acquisition is
initialization".

## `defer`, built into the type

In Go, each caller must remember:

```go
f, err := os.Open(path)
if err != nil { return err }
defer f.Close()
```

In C++ the file handle remembers for you:

```cpp
    {
        File out = open_file(path, "w");
        std::fputs("written with RAII", out.get());
    }  // closed here, on every path out of the scope, including exceptions
```

It covers early returns and exceptions, and it is not only for memory. Locks, sockets, mappings and
threads all work this way. A garbage collector handles only memory, which is why Go still needs
`defer`.

## Who owns this?

| Type | Meaning | Cost |
|---|---|---|
| `T` (plain value) | I contain it | none |
| `std::unique_ptr<T>` | I am the only owner, and it is on the heap | one allocation |
| `std::shared_ptr<T>` | Several owners; the last one frees it | allocation + atomic counting |
| `T&`, `T*` | I only look at it | none |

Choose from the top down. Most objects should be plain values. Ownership in a program usually forms a
tree, and the example's `Node` shows it: a parent owns its children through `unique_ptr`, and children
point back with a plain pointer.

## `unique_ptr`

```cpp
    auto a = std::make_unique<int>(7);
    // auto b = a;            // error: copying would create two owners
    auto b = std::move(a);  // a is now null
```

It is the size of a raw pointer and adds no cost to access. Reach for it when an object is
polymorphic (chapter 10), is optional and large, or must keep its address while its owner moves.

## `shared_ptr`

This is reference counting, not garbage collection. Two consequences:

- Each copy is an atomic increment, which gets expensive when many threads do it.
- Two objects that share each other are **never freed**. Make one direction a `std::weak_ptr`.

If `shared_ptr` appears everywhere, the design has probably not decided who owns what. Pass
`const T&` to functions that only use the object.

## The rule of zero

If every member cleans up after itself, your class needs no destructor, copy or move functions. The
compiler generates correct ones. Aim for this in nearly every class you write.

## Best practices

- Never write `new` or `delete` in application code. Use `make_unique`, or a container.
- Wrap each C handle in a small RAII type once, as `File` does.
- Take a `unique_ptr<T>` parameter by value only to take ownership. Otherwise take `T&`.

## Exercises

1. Write an RAII `Timer` that prints the elapsed time when its scope ends.
2. Give `Node` a `shared_ptr` to its parent *and* `shared_ptr` children. Run it in the `debug` preset
   and read the leak report.
