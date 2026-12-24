#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// Return a small struct instead of multiple values: the fields have names.
struct DivResult {
    int quotient;
    int remainder;
};

// [[nodiscard]]: the compiler warns if the caller ignores the result.
[[nodiscard]] DivResult divide(int a, int b) { return {.quotient = a / b, .remainder = a % b}; }

// Overloading: same name, different parameter types. Go does not have this.
std::string describe(int v) { return std::format("int {}", v); }
std::string describe(std::string_view v) { return std::format("text {}", v); }

// Default argument.
int scale(int v, int factor = 10) { return v * factor; }

// How to choose a parameter type:
int read_small(int v) { return v + 1; }                               // cheap to copy: by value
std::size_t read_big(const std::vector<int>& v) { return v.size(); }  // read-only: const&
void modify(std::vector<int>& v) { v.push_back(4); }                  // changes caller's object: &

int main() {
    // Structured bindings unpack the struct, like q, r := divide(17, 5).
    const auto [q, r] = divide(17, 5);
    CHECK(q == 3 && r == 2);

    println("{} / {}", describe(7), describe("seven"));
    CHECK(scale(3) == 30 && scale(3, 2) == 6);

    std::vector<int> v{1, 2, 3};
    modify(v);
    CHECK(read_big(v) == 4 && read_small(1) == 2);

    // --- Range-for. `const auto&` avoids copying each element.
    int sum = 0;
    for (const auto& x : v) sum += x;
    CHECK(sum == 10);

    for (auto& x : v) x *= 2;  // & gives access to the element itself
    CHECK(v[0] == 2);

    // --- Index loop, when the index is needed
    for (std::size_t i = 0; i < v.size(); ++i) println("v[{}]={}", i, v[i]);

    // --- if with an initializer, as in `if v, ok := m[k]; ok`
    std::map<std::string, int> ages{{"ana", 30}, {"budi", 25}};
    if (auto it = ages.find("budi"); it != ages.end()) {
        println("{} is {}", it->first, it->second);
    }
    for (const auto& [name, age] : ages) println("{}={}", name, age);

    // --- switch falls through unless you break (the opposite of Go)
    int hits = 0;
    switch (q) {
        case 1: break;
        case 3: ++hits; [[fallthrough]];  // says the fall-through is deliberate
        case 4: ++hits; break;
        default: hits = -1;
    }
    CHECK(hits == 2);

    // --- A lambda is a function literal; captures are written explicitly
    int counter = 0;
    auto next = [&counter] { return ++counter; };  // capture by reference
    next();
    next();
    CHECK(counter == 2);
}
