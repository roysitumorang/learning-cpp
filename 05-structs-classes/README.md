# 05. Structs and classes

**Run:** `./build/release/ch05_classes` · **Code:** [classes.cpp](classes.cpp)

## `struct` or `class`?

They are the same feature. The only difference is that `struct` members are public by default and
`class` members are private. The convention:

- **`struct`** for plain data where any combination of values is fine, such as `Point`.
- **`class`** when some states are invalid and methods must protect them, such as `Account`.

Privacy is per class, not per package as in Go.

## Constructors replace `NewAccount()`

```cpp
    explicit Account(std::string owner, std::int64_t cents = 0)
        : owner_(std::move(owner)), cents_(cents) {  // member initializer list
        if (cents < 0) throw std::invalid_argument("negative opening balance");
    }
```

- The part after `:` initializes the members directly. Assigning them inside the body would first
  build empty ones and then overwrite them.
- `explicit` stops silent conversions. Put it on every constructor that takes one argument.
- In Go, anyone can write `Account{}` and skip your constructor. In C++ they cannot. Once you
  define a constructor, every object goes through one.

## `const` methods

| Go | C++ |
|---|---|
| `func (a Account) Balance()` (works on a copy) | no direct equivalent |
| `func (a *Account) Deposit()` | `void deposit(std::int64_t cents)` |
| no equivalent | `std::int64_t balance() const` (works on the original, cannot modify it) |

Mark every method that does not modify the object `const`. Without it, the method cannot be called
through a `const Account&`, which is how most functions receive one.

## Destructors: the heart of C++

`~Tracer()` runs automatically when the object goes out of scope, in reverse order of construction:

```cpp
    {
        Tracer a{"a", log};
        Tracer b{"b", log};
    }
```

The log reads `+a +b -b -a`. It is like `defer`, with two differences: it runs at the end of the
**block** rather than the function, and the *type* takes care of it, so users cannot forget.
Chapter 7 builds everything on this.

## Comparison and operators

One line gives you all six comparison operators:

```cpp
    auto operator<=>(const Point&) const = default;
```

Go structs get `==` for free. In C++ you ask for it. You can also define `+`, `[]` and others, but do
so only where the meaning is obvious.

## Best practices

- Make invalid objects impossible: check in the constructor, keep the data private.
- Declare members in the order you initialize them. C++ always uses the declaration order.
- Do not write getters and setters for everything. If all of them exist, use a `struct`.
- Prefer putting one object inside another over inheritance, exactly as in Go.

## Exercises

1. Add `transfer(Account& from, Account& to, std::int64_t cents)` that either fully succeeds or
   changes nothing.
2. Add a third `Tracer` in a nested block. Predict the log before you run it.
