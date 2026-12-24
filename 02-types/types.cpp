#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// Scoped enum: a real type, unlike Go's const + iota over a plain integer.
enum class Status : std::uint8_t { Pending, Active, Closed };

constexpr const char* to_string(Status s) {
    switch (s) {
        case Status::Pending: return "pending";
        case Status::Active: return "active";
        case Status::Closed: return "closed";
    }
    return "unknown";
}

// constexpr: may run at compile time.
constexpr std::int64_t square(std::int64_t x) { return x * x; }

struct Config {
    int port{8080};  // default member initializers replace Go's zero values
    double timeout_seconds{1.5};
    bool verbose{};  // {} means "value-initialize": false here
};

int main() {
    // --- Declaring variables
    int count{42};  // int32 on every mainstream platform
    std::int64_t big{1LL << 40};
    auto ratio = 0.5;                   // type deduced, like :=
    const int limit = 100;              // immutable after initialization (may be a runtime value)
    constexpr auto kArea = square(12);  // computed by the compiler
    static_assert(kArea == 144);        // a test that runs at compile time

    println("{} {} {} {} {}", count, big, ratio, limit, kArea);

    // --- auto drops const and references; ask for them explicitly
    const auto copy = count;  // independent copy
    auto& alias = count;      // another name for count
    alias = 43;
    CHECK(count == 43 && copy == 42);

    // --- Braces reject lossy conversions, parentheses and = do not
    double pi = 3.99;
    int truncated = static_cast<int>(pi);  // explicit, like int(pi) in Go
    // int bad{pi};                        // error: narrowing conversion
    CHECK(truncated == 3);

    // --- Integers: unsigned wraps, signed overflow is undefined behavior
    std::uint8_t byte = 255;
    ++byte;
    CHECK(byte == 0);
    CHECK(std::numeric_limits<std::int32_t>::max() == 2147483647);

    // Mixing signed and unsigned converts the signed side: -1 becomes huge.
    CHECK(std::cmp_less(-1, 1U));  // the safe comparison
    // CHECK(-1 < 1U);             // false! compilers warn with -Wextra

    // --- Enums
    Status s = Status::Active;
    println("status={} raw={}", to_string(s), std::to_underlying(s));
    static_assert(sizeof(Status) == 1);

    // --- Structs with defaults, and designated initializers
    Config cfg{.port = 9000};
    println("port={} timeout={} verbose={}", cfg.port, cfg.timeout_seconds, cfg.verbose);
    CHECK(cfg.port == 9000 && cfg.timeout_seconds == 1.5 && !cfg.verbose);

    // --- Fixed-size arrays are values, as in Go
    std::array<int, 3> a{1, 2, 3};
    auto b = a;  // copies all three elements
    b[0] = 99;
    CHECK(a[0] == 1);
}
