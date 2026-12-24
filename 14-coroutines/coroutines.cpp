#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "alloc_counter.hpp"
#include "check.hpp"
#include "generator.hpp"
#include "print.hpp"

using lc::println;

// Any function that contains co_yield, co_return or co_await is a coroutine.
Generator<std::uint64_t> fibonacci() {
    std::uint64_t a = 0, b = 1;
    while (true) {
        co_yield a;  // pause here and hand `a` to the caller
        a = std::exchange(b, a + b);
    }
}

// Parameters by value: they are copied into the coroutine frame.
// A reference parameter could dangle after the first suspension.
Generator<std::string_view> split(std::string_view text, char sep) {
    while (true) {
        const auto pos = text.find(sep);
        co_yield text.substr(0, pos);
        if (pos == std::string_view::npos) co_return;
        text.remove_prefix(pos + 1);
    }
}

int main() {
    for (std::uint64_t f : fibonacci()) {
        if (f > 50) break;  // the generator's destructor frees the suspended frame
        println("{}", f);
    }

    std::vector<std::string_view> parts;
    parts.reserve(8);
    const auto allocs = lc::count_allocs([&] {
        for (std::string_view part : split("a,b,,c", ',')) parts.push_back(part);
    });
    CHECK(parts == std::vector<std::string_view>{"a", "b", "", "c"});

    // One allocation for the frame, however many values are produced.
    // The compiler may remove even that one if it can inline everything.
    println("4 values, {} allocation(s)", allocs.count);
    CHECK(allocs.count <= 1);
}
