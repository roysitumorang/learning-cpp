#include <string_view>

#include "check.hpp"
#include "greeting.hpp"
#include "print.hpp"

using lc::println;

int main(int argc, char** argv) {
    // argv[0] is the program name, just like os.Args[0].
    const std::string_view name = argc > 1 ? argv[1] : "gopher";
    println("{}", greeting::make(name));
    println("compiled as C++ {}", __cplusplus);

    CHECK(greeting::make("C++") == "Hello, C++!");
    return 0;  // the process exit code; optional in main
}
