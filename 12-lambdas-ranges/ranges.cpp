#include <algorithm>
#include <functional>
#include <memory>
#include <numeric>
#include <ranges>
#include <string>
#include <vector>

#include "alloc_counter.hpp"
#include "check.hpp"
#include "print.hpp"

using lc::println;

struct Employee {
    std::string name;
    std::string team;
    int salary;
};

int main() {
    // ===== Lambdas =====
    int factor = 3;
    auto by_value = [factor](int v) { return v * factor; };  // copies factor now
    auto by_ref = [&factor](int v) { return v * factor; };   // sees later changes
    factor = 10;
    CHECK(by_value(2) == 6 && by_ref(2) == 20);

    auto counter = [n = 0]() mutable { return ++n; };  // private state inside the lambda
    counter();
    CHECK(counter() == 2);

    auto owned = std::make_unique<int>(5);
    auto holder = [p = std::move(owned)] { return *p; };  // move a resource into the lambda
    CHECK(holder() == 5);

    // ===== Algorithms with projections =====
    std::vector<Employee> staff{
        {"ana", "core", 90}, {"budi", "web", 70}, {"citra", "core", 120}, {"dewi", "web", 95}};

    std::ranges::sort(staff, std::greater{}, &Employee::salary);  // sort by a member
    CHECK(staff.front().name == "citra");

    const auto it = std::ranges::find(staff, "budi", &Employee::name);
    CHECK(it != staff.end() && it->salary == 70);
    CHECK(std::ranges::count(staff, "core", &Employee::team) == 2);
    CHECK(std::ranges::any_of(staff, [](const auto& e) { return e.salary > 100; }));

    // Only the top 2 matter? Do not sort everything.
    std::vector<int> scores{5, 9, 1, 7, 3};
    std::ranges::partial_sort(scores, scores.begin() + 2, std::greater{});
    CHECK(scores[0] == 9 && scores[1] == 7);

    // ===== Views: lazy pipelines, evaluated one element at a time =====
    int total = 0;
    const auto allocs = lc::count_allocs([&] {
        // clang-format off
        auto salaries = staff
                      | std::views::filter([](const Employee& e) { return e.team == "core"; })
                      | std::views::transform(&Employee::salary);
        // clang-format on
        for (int s : salaries) total += s;
    });
    println("core team total = {}, allocations = {}", total, allocs.count);
    CHECK(total == 210 && allocs.count == 0);

    // Build a container from a view.
    auto squares = std::views::iota(1, 6) | std::views::transform([](int i) { return i * i; });
    const std::vector<int> v(squares.begin(), squares.end());
    CHECK(v == std::vector{1, 4, 9, 16, 25});
    CHECK(std::accumulate(v.begin(), v.end(), 0) == 55);

    // enumerate in Go: for i, name := range names
    for (std::size_t i = 0; const auto& e : staff) println("{} {}", i++, e.name);
}
