// A very small benchmark helper that prints the same columns as
// `go test -bench . -benchmem`. For real projects use Google Benchmark.
#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <string_view>

#include "alloc_counter.hpp"
#include "print.hpp"

namespace lc {

// Forces the compiler to produce `value`, so it cannot delete the work
// that computed it. Same purpose as assigning to a package-level sink in Go.
template <class T>
inline void do_not_optimize(const T& value) {
    asm volatile("" : : "r,m"(value) : "memory");
}

struct BenchResult {
    double ns_per_op = 0;
    double allocs_per_op = 0;
    double bytes_per_op = 0;
};

template <class F>
BenchResult bench(std::string_view name, F&& fn) {
    using Clock = std::chrono::steady_clock;
    auto run = [&](std::size_t n) {
        const auto start = Clock::now();
        for (std::size_t i = 0; i < n; ++i) fn();
        return std::chrono::duration<double, std::nano>(Clock::now() - start).count();
    };

    // Grow the iteration count until one run takes at least 5 ms. The cap matters
    // when the compiler has deleted fn's body: that loop would never get there.
    constexpr std::size_t kMaxIterations = 1'000'000'000;
    std::size_t n = 1;
    double ns = run(n);
    while (ns < 5e6 && n < kMaxIterations) {
        n *= ns < 5e5 ? 10 : 2;
        ns = run(n);
    }

    // The fastest of several runs has the least noise from the rest of the system.
    double best = ns;
    AllocStats allocs;
    for (int i = 0; i < 5; ++i) {
        allocs = count_allocs([&] { best = std::min(best, run(n)); });
    }

    const auto ops = static_cast<double>(n);
    const BenchResult r{best / ops, static_cast<double>(allocs.count) / ops,
                        static_cast<double>(allocs.bytes) / ops};
    println("{:<34} {:>12.1f} ns/op {:>10.0f} B/op {:>8.0f} allocs/op", name, r.ns_per_op,
            r.bytes_per_op, r.allocs_per_op);
    return r;
}

}  // namespace lc
