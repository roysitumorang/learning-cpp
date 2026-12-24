// Deliberate bugs, one per argument. Build with the `debug` preset (or `tsan`
// for the race) and run, for example:  build/debug/ch16_bugs use-after-free
// Without an argument the program only lists the bugs.
#include <cstdio>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "print.hpp"

using lc::println;

// noinline and volatile keep the optimizer from hiding the bug.
[[gnu::noinline]] int read(const int* p) { return *p; }

void use_after_free() {
    auto p = std::make_unique<int>(42);
    const int* raw = p.get();
    p.reset();
    println("{}", read(raw));
}

void invalidated_reference() {
    std::vector<int> v{1, 2, 3};
    v.shrink_to_fit();
    const int* first = &v[0];
    v.push_back(4);  // reallocates; `first` points into the freed array
    println("{}", read(first));
}

void dangling_view() {
    std::string_view view = std::string("a temporary string that lives on the heap");
    println("{}", view);  // the string died at the end of the previous line
}

void out_of_bounds() {
    std::vector<int> v{1, 2, 3};
    volatile std::size_t i = 3;
    println("{}", read(v.data() + i));
}

void signed_overflow() {
    volatile int big = std::numeric_limits<int>::max();
    println("{}", big + 1);
}

void data_race() {
    int n = 0;
    {
        std::jthread a([&n] {
            for (int i = 0; i < 100'000; ++i) ++n;
        });
        std::jthread b([&n] {
            for (int i = 0; i < 100'000; ++i) ++n;
        });
    }
    println("{} (expected 200000)", n);
}

int main(int argc, char** argv) {
    struct Bug {
        std::string_view name;
        void (*run)();
    };
    constexpr Bug kBugs[]{
        {"use-after-free", use_after_free},   {"invalidated-reference", invalidated_reference},
        {"dangling-view", dangling_view},     {"out-of-bounds", out_of_bounds},
        {"signed-overflow", signed_overflow}, {"data-race", data_race},
    };
    if (argc > 1) {
        for (const auto& bug : kBugs) {
            if (bug.name == argv[1]) {
                bug.run();
                println("no crash. Undefined behavior does not have to look wrong.");
                return 0;
            }
        }
        println("unknown bug: {}", argv[1]);
        return 1;
    }
    println("usage: ch16_bugs <name>");
    for (const auto& bug : kBugs) println("  {}", bug.name);
}
