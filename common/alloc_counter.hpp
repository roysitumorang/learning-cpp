// Counts heap allocations, like testing.AllocsPerRun in Go.
// Targets that use this must link alloc_counter.cpp (ALLOC in CMakeLists.txt).
#pragma once

#include <cstddef>

namespace lc {

struct AllocStats {
    std::size_t count = 0;
    std::size_t bytes = 0;
};

// Totals since the program started, across all threads.
AllocStats alloc_stats() noexcept;

// Runs fn once and returns what it allocated.
template <class F>
AllocStats count_allocs(F&& fn) {
    const AllocStats before = alloc_stats();
    fn();
    const AllocStats after = alloc_stats();
    return {after.count - before.count, after.bytes - before.bytes};
}

}  // namespace lc
