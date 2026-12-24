// The log format, shared by both versions:
//   <timestamp> <method> <path> <status> <bytes> <latency_us>
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "print.hpp"

struct Stats {
    std::uint64_t requests = 0;
    std::uint64_t errors = 0;  // status >= 500
    std::uint64_t bytes = 0;
    std::uint64_t latency_us = 0;

    void add(unsigned status, std::uint64_t size, std::uint64_t latency) {
        ++requests;
        errors += status >= 500;
        bytes += size;
        latency_us += latency;
    }
    void merge(const Stats& o) {
        requests += o.requests;
        errors += o.errors;
        bytes += o.bytes;
        latency_us += o.latency_us;
    }
    bool operator==(const Stats&) const = default;
};

struct Row {
    std::string path;
    Stats stats;
    bool operator==(const Row&) const = default;
};

struct Report {
    std::vector<Row> rows;  // busiest path first, ties by name
    std::uint64_t skipped = 0;
    bool operator==(const Report&) const = default;
};

inline void sort_rows(std::vector<Row>& rows) {
    std::ranges::sort(rows, [](const Row& a, const Row& b) {
        if (a.stats.requests != b.stats.requests) return a.stats.requests > b.stats.requests;
        return a.path < b.path;
    });
}

inline void print_report(const Report& report) {
    lc::println("{:<28} {:>10} {:>8} {:>14} {:>10}", "path", "requests", "errors", "bytes",
                "avg us");
    for (std::size_t i = 0; i < report.rows.size() && i < 10; ++i) {
        const auto& [path, s] = report.rows[i];
        lc::println("{:<28} {:>10} {:>8} {:>14} {:>10}", path, s.requests, s.errors, s.bytes,
                    s.latency_us / s.requests);
    }
    lc::println("{} paths, {} malformed lines skipped", report.rows.size(), report.skipped);
}
