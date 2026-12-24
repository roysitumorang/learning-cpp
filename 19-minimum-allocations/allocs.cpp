// Every technique here is measured: "before" and "after" are heap allocations.
#include <array>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <format>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "alloc_counter.hpp"
#include "bench.hpp"
#include "check.hpp"
#include "print.hpp"

using lc::count_allocs;
using lc::do_not_optimize;
using lc::println;

template <class Before, class After>
void compare(std::string_view technique, std::size_t expected_after, Before before, After after) {
    const auto b = count_allocs(before).count;
    const auto a = count_allocs(after).count;
    println("{:<44} {:>6} -> {}", technique, b, a);
    CHECK(a < b && a <= expected_after);
}

// ----- 1. Parameters
std::size_t length_ref(const std::string& s) { return s.size(); }  // a literal builds a string
std::size_t length_view(std::string_view s) { return s.size(); }   // a literal is just viewed

// ----- 2. Splitting
std::vector<std::string> split_copy(std::string_view s, char sep) {
    std::vector<std::string> out;
    while (true) {
        const auto pos = s.find(sep);
        out.emplace_back(s.substr(0, pos));
        if (pos == std::string_view::npos) return out;
        s.remove_prefix(pos + 1);
    }
}

template <class F>
void split_each(std::string_view s, char sep, F&& on_field) {
    while (true) {
        const auto pos = s.find(sep);
        on_field(s.substr(0, pos));
        if (pos == std::string_view::npos) return;
        s.remove_prefix(pos + 1);
    }
}

// ----- 3. Append-style API, like strconv.AppendInt: the caller owns the buffer
struct Order {
    int id;
    std::string_view item;
    int quantity;
};
std::string render(const Order& o) {
    return "order=" + std::to_string(o.id) + " item=" + std::string(o.item) +
           " quantity=" + std::to_string(o.quantity);
}
void append_order(std::string& out, const Order& o) {
    std::format_to(std::back_inserter(out), "order={} item={} quantity={}", o.id, o.item,
                   o.quantity);
}

// ----- 4. Transparent hashing: look up a std::string key with a string_view
struct StringHash {
    using is_transparent = void;  // opts in to lookup by other types
    std::size_t operator()(std::string_view s) const noexcept {
        return std::hash<std::string_view>{}(s);
    }
};
using FastMap = std::unordered_map<std::string, int, StringHash, std::equal_to<>>;

// ----- 5. Callables
int call_function(const std::function<int(int)>& f) { return f(1); }
template <std::invocable<int> F>
int call_template(F&& f) {
    return f(1);
}

int main() {
    const std::string_view csv = "2026-12-24T11:26:00Z,application-server-01,/api/v1/customers";

    println("{:<44} {:>6}", "technique", "heap allocations");

    // Short strings live inside the std::string object: up to 15 chars in GCC's library.
    compare(
        "short string instead of long", 0,
        [] {
            std::string s(40, 'x');
            do_not_optimize(s);
        },
        [] {
            std::string s(10, 'x');
            do_not_optimize(s);
        });

    compare(
        "string_view parameter", 0,
        [] { do_not_optimize(length_ref("a literal longer than fifteen characters")); },
        [] { do_not_optimize(length_view("a literal longer than fifteen characters")); });

    compare(
        "split into views, no vector", 0, [&] { do_not_optimize(split_copy(csv, ',')); },
        [&] { split_each(csv, ',', [](std::string_view f) { do_not_optimize(f); }); });

    compare(
        "reserve before filling (1000 items)", 1,
        [] {
            std::vector<int> v;
            for (int i = 0; i < 1000; ++i) v.push_back(i);
            do_not_optimize(v.data());
        },
        [] {
            std::vector<int> v;
            v.reserve(1000);
            for (int i = 0; i < 1000; ++i) v.push_back(i);
            do_not_optimize(v.data());
        });

    // clear() keeps the capacity, like buf = buf[:0].
    compare(
        "reuse one buffer for 1000 messages", 1,
        [] {
            for (int i = 0; i < 1000; ++i)
                do_not_optimize(render({.id = i, .item = "mechanical keyboard", .quantity = 2}));
        },
        [] {
            std::string buf;
            buf.reserve(128);
            for (int i = 0; i < 1000; ++i) {
                buf.clear();
                append_order(buf, {.id = i, .item = "mechanical keyboard", .quantity = 2});
                do_not_optimize(buf.data());
            }
        });

    compare(
        "format into a stack buffer", 0,
        [] { do_not_optimize(std::format("temperature is {:.2f} degrees", 21.5)); },
        [] {
            std::array<char, 64> buf;
            const auto r =
                std::format_to_n(buf.data(), buf.size(), "temperature is {:.2f} degrees", 21.5);
            do_not_optimize(std::string_view(buf.data(), r.out));
        });

    std::unordered_map<std::string, int> plain{{"/api/v1/customers", 1}};
    FastMap fast{{"/api/v1/customers", 1}};
    const std::string_view key = csv.substr(csv.rfind(',') + 1);
    compare(
        "map lookup by string_view", 0, [&] { do_not_optimize(plain.find(std::string(key))); },
        [&] { do_not_optimize(fast.find(key)); });

    const std::vector<std::string> names(100, std::string(30, 'n'));
    compare(
        "for (const auto& x) over 100 strings", 0,
        [&] {
            for (auto x : names) do_not_optimize(x);
        },
        [&] {
            for (const auto& x : names) do_not_optimize(x);
        });

    // A map's element type is pair<const Key, V>. Leaving out the const makes a
    // different type, so every element is converted, meaning copied. -Wall warns about
    // it; the warning is silenced here for the demo.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wrange-loop-construct"
    std::map<std::string, int> ages;
    for (int i = 0; i < 100; ++i) ages.emplace(std::string(30, 'k') + std::to_string(i), i);
    compare(
        "map loop: auto& instead of a wrong pair type", 0,
        [&] {
            for (const std::pair<std::string, int>& kv : ages) do_not_optimize(kv);
        },
        [&] {
            for (const auto& kv : ages) do_not_optimize(kv);
        });
#pragma GCC diagnostic pop

    const std::array<int, 16> weights{1, 2, 3};
    compare(
        "template callable instead of std::function", 0,
        [&] { do_not_optimize(call_function([weights](int i) { return weights[1] + i; })); },
        [&] { do_not_optimize(call_template([weights](int i) { return weights[1] + i; })); });

    compare(
        "make_shared (object + counter together)", 1,
        [] { do_not_optimize(std::shared_ptr<int>(new int(1))); },
        [] { do_not_optimize(std::make_shared<int>(1)); });

    // ----- What it buys in time
    println("");
    lc::bench("render 1 order, new string", [] {
        do_not_optimize(render({.id = 7, .item = "mechanical keyboard", .quantity = 2}));
    });
    std::string buf;
    lc::bench("render 1 order, reused buffer", [&] {
        buf.clear();
        append_order(buf, {.id = 7, .item = "mechanical keyboard", .quantity = 2});
        do_not_optimize(buf.data());
    });
    lc::bench("render 1 order, to_chars", [&] {
        std::array<char, 16> num;
        auto put_int = [&](int v) {
            const auto r = std::to_chars(num.data(), num.data() + num.size(), v);
            buf.append(num.data(), r.ptr);
        };
        buf.clear();
        buf += "order=";
        put_int(7);
        buf += " item=";
        buf += "mechanical keyboard";
        buf += " quantity=";
        put_int(2);
        do_not_optimize(buf.data());
    });
}
