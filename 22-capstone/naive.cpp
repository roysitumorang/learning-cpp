// Usage: ch22_naive <file>
#include "naive.hpp"

#include <fstream>

#include "timing.hpp"

int main(int argc, char** argv) {
    if (argc < 2) {
        lc::println("usage: ch22_naive <file>");
        return 2;
    }
    std::ifstream in(argv[1]);
    if (!in) {
        lc::println("cannot open {}", argv[1]);
        return 1;
    }
    print_report(timed([&] { return analyze_naive(in); }));
}
