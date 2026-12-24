#include <cstddef>
#include <list>
#include <numeric>
#include <vector>

#include "bench.hpp"
#include "check.hpp"

using lc::bench;
using lc::do_not_optimize;
using lc::println;

// noinline: each version is compiled on its own, so neighbouring code in main
// cannot influence how the loop is optimized.
template <class Container>
[[gnu::noinline]] int sum_of(const Container& container) {
    int sum = 0;
    for (int x : container) sum += x;
    return sum;
}

int main() {
    // --- Trap 1: the compiler deletes work whose result is never used
    std::vector<int> v(10'000);
    std::iota(v.begin(), v.end(), 0);
    println("-- summing 10k ints");
    bench("result ignored (meaningless!)", [&] {
        int sum = 0;
        for (int x : v) sum += x;
        (void)sum;
    });
    bench("result kept", [&] {
        int sum = 0;
        for (int x : v) sum += x;
        do_not_optimize(sum);
    });

    // --- Growing versus reserving
    println("-- building a vector of 1000 ints");
    const auto grow = bench("push_back", [] {
        std::vector<int> out;
        for (int i = 0; i < 1000; ++i) out.push_back(i);
        do_not_optimize(out.data());
    });
    const auto reserved = bench("reserve + push_back", [] {
        std::vector<int> out;
        out.reserve(1000);
        for (int i = 0; i < 1000; ++i) out.push_back(i);
        do_not_optimize(out.data());
    });
    CHECK(reserved.allocs_per_op < grow.allocs_per_op);

    // --- Same big-O, very different constant factor
    println("-- iterating 10k elements");
    const std::list<int> list(v.begin(), v.end());
    bench("std::vector", [&] { do_not_optimize(sum_of(v)); });
    bench("std::list", [&] { do_not_optimize(sum_of(list)); });
}
