#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <numeric>
#include <random>
#include <string_view>
#include <thread>
#include <vector>

#include "bench.hpp"
#include "check.hpp"

using lc::bench;
using lc::do_not_optimize;
using lc::println;

// --- Padding: members are aligned, so their order changes the size (same rule as Go)
struct Wasteful {
    bool active;       // 1 byte + 7 padding
    std::int64_t id;   // 8
    bool admin;        // 1 + 3 padding
    std::int32_t age;  // 4
    bool verified;     // 1 + 7 padding
};
struct Compact {
    std::int64_t id;
    std::int32_t age;
    bool active;
    bool admin;
    bool verified;  // + 1 padding
};
static_assert(sizeof(Wasteful) == 32 && sizeof(Compact) == 16);

// --- Array of structs versus struct of arrays
struct Particle {
    float x, y, z;
    float vx, vy, vz;
    float mass;
    std::uint32_t id;
};
struct Particles {
    std::vector<float> x, y, z, vx, vy, vz, mass;
    std::vector<std::uint32_t> id;
    explicit Particles(std::size_t n)
        : x(n), y(n), z(n), vx(n, 1.0F), vy(n), vz(n), mass(n), id(n) {}
};

// --- False sharing: two threads, two variables, one 64-byte cache line
struct SharedLine {
    std::atomic<std::uint64_t> a{0};
    std::atomic<std::uint64_t> b{0};
};
struct SeparateLines {
    alignas(64) std::atomic<std::uint64_t> a{0};
    alignas(64) std::atomic<std::uint64_t> b{0};
};

template <class T>
double count_in_parallel() {
    constexpr int kRounds = 5'000'000;
    T counters;
    const auto start = std::chrono::steady_clock::now();
    {
        auto work = [](std::atomic<std::uint64_t>& c) {
            for (int i = 0; i < kRounds; ++i) c.fetch_add(1, std::memory_order_relaxed);
        };
        std::jthread t1([&] { work(counters.a); });
        std::jthread t2([&] { work(counters.b); });
    }
    CHECK(counters.a == kRounds && counters.b == kRounds);
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
        .count();
}

int main() {
    println("Wasteful = {} bytes, Compact = {} bytes", sizeof(Wasteful), sizeof(Compact));

    // --- Traversal order. One flat vector, not a vector of vectors.
    constexpr std::size_t kSize = 2048;
    std::vector<int> grid(kSize * kSize, 1);
    println("-- summing a {0}x{0} grid", kSize);
    // do_not_optimize inside the outer loop also stops GCC from swapping the two
    // loops, which -O3 otherwise does here: it knows this optimization too.
    bench("row by row", [&] {
        for (std::size_t r = 0; r < kSize; ++r) {
            int sum = 0;
            for (std::size_t c = 0; c < kSize; ++c) sum += grid[r * kSize + c];
            do_not_optimize(sum);
        }
    });
    bench("column by column", [&] {
        for (std::size_t c = 0; c < kSize; ++c) {
            int sum = 0;
            for (std::size_t r = 0; r < kSize; ++r) sum += grid[r * kSize + c];
            do_not_optimize(sum);
        }
    });

    // --- Indirection: the same objects, reached directly or through pointers
    constexpr std::size_t kCount = 1'000'000;
    std::vector<Compact> direct(
        kCount, Compact{.id = 1, .age = 1, .active = true, .admin = false, .verified = false});
    std::vector<std::unique_ptr<Compact>> pointers;
    pointers.reserve(kCount);
    for (const auto& c : direct) pointers.push_back(std::make_unique<Compact>(c));
    std::ranges::shuffle(pointers, std::mt19937{42});  // what a long-lived heap looks like
    println("-- summing a field of {} objects", kCount);
    bench("vector<T>", [&] {
        long sum = 0;
        for (const auto& c : direct) sum += c.age;
        do_not_optimize(sum);
    });
    bench("vector<unique_ptr<T>>", [&] {
        long sum = 0;
        for (const auto& c : pointers) sum += c->age;
        do_not_optimize(sum);
    });

    // --- Layout: this loop touches 2 of the 8 fields
    std::vector<Particle> aos(
        kCount, Particle{.x = 0, .y = 0, .z = 0, .vx = 1, .vy = 0, .vz = 0, .mass = 1, .id = 0});
    Particles soa(kCount);
    println("-- x += vx * dt for {} particles", kCount);
    bench("array of structs", [&] {
        for (auto& p : aos) p.x += p.vx * 0.01F;
        do_not_optimize(aos.data());
    });
    bench("struct of arrays", [&] {
        for (std::size_t i = 0; i < soa.x.size(); ++i) soa.x[i] += soa.vx[i] * 0.01F;
        do_not_optimize(soa.x.data());
    });

    println("-- two threads, 5M increments each");
    println("{:<34} {:>12.1f} ms", "same cache line", count_in_parallel<SharedLine>());
    println("{:<34} {:>12.1f} ms", "separate cache lines", count_in_parallel<SeparateLines>());
}
