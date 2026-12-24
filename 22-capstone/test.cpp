#include <random>
#include <sstream>
#include <string>

#include "alloc_counter.hpp"
#include "check.hpp"
#include "fast.hpp"
#include "generate.hpp"
#include "naive.hpp"

int main() {
    // --- By hand: a good line, an error, two bad lines, and no final newline
    const std::string small =
        "t GET /a 200 10 5\n"
        "t GET /a 500 20 15\n"
        "too few fields\n"
        "t GET /a x 20 15\n"
        "t GET /b 200 1 1";
    const Report expected{
        .rows = {{"/a", {.requests = 2, .errors = 1, .bytes = 30, .latency_us = 20}},
                 {"/b", {.requests = 1, .errors = 0, .bytes = 1, .latency_us = 1}}},
        .skipped = 2};
    for (unsigned threads : {1U, 2U, 3U, 16U}) CHECK(analyze_fast(small, threads) == expected);
    CHECK(analyze_fast("", 4) == Report{});

    // --- Both versions must agree on a larger random log
    std::string log;
    std::mt19937 rng{7};
    generate_log(log, 50'000, rng);
    std::istringstream in(log);
    const Report naive = analyze_naive(in);
    CHECK(naive.rows.size() == 500 && naive.skipped > 0);
    for (unsigned threads : {1U, 2U, 7U}) CHECK(analyze_fast(log, threads) == naive);

    // --- Parsing must not allocate per line: only the table itself grows
    const auto allocs = lc::count_allocs([&] { (void)analyze_chunk(log); });
    lc::println("{} lines parsed with {} allocations", 50'000, allocs.count);
    CHECK(allocs.count <= 4);
}
