#pragma once

#include <cstdint>
#include <format>
#include <iterator>
#include <random>
#include <string>

// Appends `lines` log lines; about one in a thousand is malformed. Same seed, same log.
inline void generate_log(std::string& out, std::uint64_t lines, std::mt19937& rng) {
    static constexpr const char* kMethods[]{"GET", "GET", "GET", "POST", "PUT", "DELETE"};
    static constexpr unsigned kStatus[]{200, 200, 200, 200, 201, 204, 404, 500, 503};
    for (std::uint64_t i = 0; i < lines; ++i) {
        if (rng() % 1000 == 0) {
            out += "connection reset by peer\n";
            continue;
        }
        std::format_to(std::back_inserter(out),
                       "2026-12-24T11:26:{:02}Z {} /api/v1/resource/{} {} {} {}\n", rng() % 60,
                       kMethods[rng() % 6], rng() % 500, kStatus[rng() % 9], rng() % 50'000,
                       rng() % 200'000);
    }
}
