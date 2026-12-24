#include <algorithm>
#include <array>
#include <deque>
#include <map>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// string_view: pointer + length into somebody else's characters. No copy.
std::string_view first_word(std::string_view s) { return s.substr(0, s.find(' ')); }

// span: the same idea for any contiguous sequence. The closest thing to a Go slice parameter.
int sum(std::span<const int> values) {
    int total = 0;
    for (int v : values) total += v;
    return total;
}

int main() {
    // --- std::string is mutable and owns its bytes
    std::string s = "hello";
    s += " world";
    s[0] = 'H';
    CHECK(s == "Hello world" && s.size() == 11);
    CHECK(s.starts_with("Hello") && s.contains("wor") && s.find("zzz") == std::string::npos);
    CHECK(first_word(s) == "Hello");          // from std::string
    CHECK(first_word("good day") == "good");  // from a literal, still no allocation
    CHECK(std::stoi("42") == 42 && std::to_string(42) == "42");

    // --- std::vector is the default container: a slice that owns its array
    std::vector<int> v{3, 1, 2};
    v.reserve(10);           // capacity 10, length still 3
    v.push_back(5);          // append
    v.insert(v.begin(), 0);  // O(n), shifts everything
    std::ranges::sort(v);
    CHECK(v == std::vector<int>{0, 1, 2, 3, 5});
    v.pop_back();
    std::erase_if(v, [](int x) { return x % 2 == 0; });
    CHECK(v == std::vector<int>{1, 3});

    // --- One function accepts vectors, arrays and sub-ranges
    std::array<int, 4> arr{1, 2, 3, 4};
    CHECK(sum(v) == 4 && sum(arr) == 10);
    CHECK(sum(std::span(arr).subspan(1, 2)) == 5);  // arr[1:3]

    // --- Hash map
    std::unordered_map<std::string, int> stock{{"apple", 3}};
    stock["pear"] = 7;  // insert or overwrite
    ++stock["fig"];     // inserts 0 first, then increments
    CHECK(stock.size() == 3);
    CHECK(!stock.contains("kiwi"));
    if (auto it = stock.find("apple"); it != stock.end()) it->second = 4;
    CHECK(stock.at("apple") == 4);  // at() throws if the key is missing
    auto [it, inserted] = stock.try_emplace("apple", 100);
    CHECK(!inserted && it->second == 4);
    stock.erase("pear");

    // --- Ordered map: sorted iteration, O(log n)
    std::map<std::string, int> sorted(stock.begin(), stock.end());
    for (const auto& [k, n] : sorted) println("{} = {}", k, n);
    CHECK(sorted.begin()->first == "apple");

    // --- Set and deque
    std::set<int> unique{3, 1, 3, 2};
    CHECK(unique.size() == 3);
    std::deque<int> queue{1, 2};
    queue.push_back(3);
    queue.pop_front();
    CHECK(queue.front() == 2);
}
