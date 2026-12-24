# 12. Lambdas and ranges

**Run:** `./build/release/ch12_ranges` · **Code:** [ranges.cpp](ranges.cpp)

## Lambdas

A Go closure captures variables by reference, automatically, and moves them to the heap if needed. In
C++ you write the capture list yourself:

| Capture | Meaning |
|---|---|
| `[]` | nothing |
| `[x]` | a copy of `x`, taken now |
| `[&x]` | a reference to `x`, which must still be alive when the lambda runs |
| `[p = std::move(p)]` | move `p` into the lambda |
| `[=]`, `[&]` | everything used, by copy or by reference |

```cpp
    int factor = 3;
    auto by_value = [factor](int v) { return v * factor; };  // copies factor now
    auto by_ref = [&factor](int v) { return v * factor; };   // sees later changes
```

A lambda is just an object with its captures as members. It does **not** allocate. Only wrapping it in
a `std::function` may.

**Rule:** `[&]` is fine for a lambda that is used right here, such as in `sort`. If it is stored,
returned or given to a thread, capture by value or by move, and list the names.

## Algorithms

Go's `slices` package has a few. C++ has over a hundred. The ones you will use weekly:

`sort`, `stable_sort`, `partial_sort`, `nth_element`, `find`, `find_if`, `count_if`, `any_of`,
`all_of`, `min_element`, `lower_bound` (binary search), `unique`, `reverse`, `rotate`, `copy`, `fill`.

The `std::ranges::` versions take the container directly and accept a **projection**, the member to
look at:

```cpp
    std::ranges::sort(staff, std::greater{}, &Employee::salary);  // sort by a member
```

Choosing the right one is a performance win too. `partial_sort` finds the top 10 of a million items
without sorting the rest, and `nth_element` finds a median in linear time.

## Views

```cpp
        auto salaries = staff
                      | std::views::filter([](const Employee& e) { return e.team == "core"; })
                      | std::views::transform(&Employee::salary);
```

Nothing runs until you loop over it, and there is no temporary vector: the example checks that this
takes zero allocations. It resembles Go's `iter.Seq` pipelines.

Two cautions:

- A view refers to its source. Do not return a view over a local container.
- A `transform` followed by a `filter` runs the transform twice for every element that passes. Put the
  filter first.

With GCC 14+, `std::ranges::to<std::vector>()` collects a view. With GCC 13, use
`std::vector<int> v(view.begin(), view.end())`, or `reserve` and a loop.

## Best practices

- Use an algorithm when its name says what the loop does. Otherwise a plain loop is fine.
- Pass callables as template parameters, not `std::function`, when speed matters (chapter 19).
- Keep pipelines to three or four stages. Beyond that, a loop reads better.

## Exercises

1. Print the highest-paid employee of each team.
2. Sort employees by team, then by salary descending, with a single `sort` call.
