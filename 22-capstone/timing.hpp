#pragma once

#include <chrono>
#include <cstdio>

#include "alloc_counter.hpp"

// Runs fn, then prints time and allocations to stderr so stdout stays clean.
template <class F>
auto timed(F&& fn) {
    const auto before = lc::alloc_stats();
    const auto start = std::chrono::steady_clock::now();
    auto result = fn();
    const std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - start;
    std::fprintf(stderr, "%.0f ms, %zu allocations\n", ms.count(),
                 lc::alloc_stats().count - before.count);
    return result;
}
