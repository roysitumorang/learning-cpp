// Usage: ch22_fast <file> [threads]
#include "fast.hpp"

#include <exception>
#include <string>
#include <thread>

#include "mapped_file.hpp"
#include "timing.hpp"

int main(int argc, char** argv) {
    if (argc < 2) {
        lc::println("usage: ch22_fast <file> [threads]");
        return 2;
    }
    try {
        const unsigned threads = argc > 2 ? static_cast<unsigned>(std::stoul(argv[2]))
                                          : std::thread::hardware_concurrency();
        print_report(timed([&] {
            const MappedFile file(argv[1]);
            return analyze_fast(file.text(), threads);
        }));
    } catch (const std::exception& e) {
        lc::println("error: {}", e.what());
        return 1;
    }
}
