// Usage: ch22_gen <file> [lines]
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <random>
#include <string>

#include "generate.hpp"
#include "print.hpp"

int main(int argc, char** argv) {
    if (argc < 2) {
        lc::println("usage: ch22_gen <file> [lines]");
        return 2;
    }
    std::uint64_t left = argc > 2 ? std::stoull(argv[2]) : 5'000'000;
    std::ofstream out(argv[1], std::ios::binary);
    std::mt19937 rng{42};
    std::string buf;
    while (left > 0 && out) {
        const auto batch = std::min<std::uint64_t>(left, 10'000);
        buf.clear();  // one buffer, reused for every batch
        generate_log(buf, batch, rng);
        out.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        left -= batch;
    }
    out.close();
    if (!out) {
        lc::println("cannot write {}", argv[1]);
        return 1;
    }
}
