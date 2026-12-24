#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <random>
#include <span>
#include <variant>
#include <vector>

#include "bench.hpp"
#include "check.hpp"

using lc::bench;
using lc::do_not_optimize;
using lc::println;

// ----- Aliasing: `out` might point into `v`, so the total must be stored on every step
[[gnu::noinline]] void sum_through_pointer(std::span<const int> v, int* out) {
    *out = 0;
    for (int x : v) *out += x;
}
[[gnu::noinline]] void sum_in_local(std::span<const int> v, int* out) {
    int total = 0;  // a local cannot alias anything: it stays in a register and vectorizes
    for (int x : v) total += x;
    *out = total;
}

// ----- Floating point: a + b + c + d has one legal order, which blocks vectorization
[[gnu::noinline]] float sum_simple(std::span<const float> v) {
    float total = 0;
    for (float x : v) total += x;
    return total;
}
[[gnu::noinline]] float sum_lanes(std::span<const float> v) {
    std::array<float, 8> lane{};  // eight independent sums, which fit SIMD registers
    std::size_t i = 0;
    for (; i + 8 <= v.size(); i += 8)
        for (std::size_t k = 0; k < 8; ++k) lane[k] += v[i + k];
    float total = 0;
    for (float l : lane) total += l;
    for (; i < v.size(); ++i) total += v[i];
    return total;
}

// ----- Dispatch
struct Op {
    virtual ~Op() = default;
    virtual int run(int x) const = 0;
};
struct Add final : Op {
    int run(int x) const override { return x + 3; }
};
struct Mul final : Op {
    int run(int x) const override { return x * 3; }
};
struct Xor final : Op {
    int run(int x) const override { return x ^ 0x55; }
};

int main() {
    std::mt19937 rng{42};

    std::vector<int> ints(100'000);
    for (auto& x : ints) x = static_cast<int>(rng() % 1000);
    println("-- sum of 100k ints");
    int a = 0, b = 0;
    bench("accumulate through a pointer", [&] {
        sum_through_pointer(ints, &a);
        do_not_optimize(a);
    });
    bench("accumulate in a local", [&] {
        sum_in_local(ints, &b);
        do_not_optimize(b);
    });
    CHECK(a == b);

    const std::vector<float> floats(100'000, 0.5F);
    println("-- sum of 100k floats");
    bench("one running total", [&] { do_not_optimize(sum_simple(floats)); });
    bench("eight lanes", [&] { do_not_optimize(sum_lanes(floats)); });
    CHECK(sum_simple(floats) == sum_lanes(floats));

    // qsort calls the comparison through a pointer; std::sort inlines it.
    println("-- sorting 100k ints");
    bench("qsort (function pointer)", [&] {
        auto copy = ints;
        std::qsort(copy.data(), copy.size(), sizeof(int), [](const void* l, const void* r) {
            const int x = *static_cast<const int*>(l), y = *static_cast<const int*>(r);
            return (x > y) - (x < y);
        });
        do_not_optimize(copy.data());
    });
    bench("std::sort (inlined lambda)", [&] {
        auto copy = ints;
        std::sort(copy.begin(), copy.end(), [](int l, int r) { return l < r; });
        do_not_optimize(copy.data());
    });

    // The cost of a virtual call is mostly the branch the CPU cannot predict.
    std::vector<std::unique_ptr<Op>> ops;
    std::vector<int> kinds;
    for (int i = 0; i < 100'000; ++i) kinds.push_back(static_cast<int>(rng() % 3));
    auto fill = [&] {
        ops.clear();
        for (int k : kinds) {
            if (k == 0)
                ops.push_back(std::make_unique<Add>());
            else if (k == 1)
                ops.push_back(std::make_unique<Mul>());
            else
                ops.push_back(std::make_unique<Xor>());
        }
    };
    auto run_all = [&] {
        std::int64_t total = 0;  // an int would overflow here; UBSan caught exactly that
        for (std::size_t i = 0; i < ops.size(); ++i) total += ops[i]->run(static_cast<int>(i));
        do_not_optimize(total);
    };
    println("-- 100k virtual calls, 3 types");
    fill();
    bench("types in random order", run_all);
    std::ranges::sort(kinds);
    fill();
    bench("grouped by type", run_all);
}
