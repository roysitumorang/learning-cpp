# 10. Interfaces

**Run:** `./build/release/ch10_interfaces` · **Code:** [interfaces.cpp](interfaces.cpp)

Go has one kind of interface. C++ has several tools, and the first question is: **is the type known at
compile time?**

| | Decided at | Set of types | Cost | Like in Go |
|---|---|---|---|---|
| Concepts | compile time | open | none, inlined | generic constraints |
| `std::variant` | run time | **closed** | a branch, stored inline | a type switch over a fixed list |
| Virtual functions | run time | open | indirect call, usually on the heap | interfaces |
| `std::function` | run time | any callable | indirect call, may allocate | func values |

## Virtual functions

```cpp
class Notifier {
  public:
    virtual ~Notifier() = default;                    // required: we delete through a base pointer
    virtual bool send(std::string_view message) = 0;  // = 0 means "no implementation here"
};
```

Unlike Go, a type must **name** the interface it implements: `class EmailNotifier final : public
Notifier`. Three habits prevent most mistakes:

- Give the base class a virtual destructor. Without one, deleting through a `Notifier*` is undefined.
- Write `override` on every implementation, so a typo in the signature is a compile error.
- Hold such objects by `unique_ptr` or reference. Assigning a derived object to a base *value* cuts
  off the derived part ("slicing").

In memory, a Go interface value is two words (type, data). In C++ the hidden type pointer sits
**inside the object**, so each object grows by 8 bytes and a `Notifier*` is a single word.

## Concepts

These feel the most like Go, because a type satisfies them **without mentioning them**:

```cpp
template <class T>
concept Shape = requires(const T& s) {
    { s.area() } -> std::convertible_to<double>;
};
```

The compiler creates a separate copy of the function for each type, so calls can be inlined. The
limit: you cannot put different types in one vector this way.

## `variant`

When you know every type in advance, `std::variant<Circle, Rect>` holds one of them **inline**. A
`vector` of variants is one contiguous block with no allocation per element. `std::visit` picks the
right branch, and forgetting a type is a compile error, which Go's type switch does not offer.

## Best practices

- Known at compile time: use concepts. A fixed list: use `variant`. Open, such as plugins or test
  fakes: use virtual functions.
- Keep interfaces small, and keep inheritance one level deep: an interface and its implementations.
- Mark implementations `final`. It documents intent and lets the compiler skip the indirect call.

## Exercises

1. Add a `Triangle` to `AnyShape`. Which function stops compiling, and why is that good?
2. Write a `Logger` as a virtual interface, then as a concept. Which suits unit tests better?
