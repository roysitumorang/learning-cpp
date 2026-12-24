#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// ===== A lookup table built by the compiler =====
constexpr std::array<std::uint32_t, 256> make_crc_table() {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t i = 0; i < 256; ++i) {
        std::uint32_t c = i;
        for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320U ^ (c >> 1) : c >> 1;
        table[i] = c;
    }
    return table;
}
constexpr auto kCrcTable = make_crc_table();  // stored in the binary, no startup cost

constexpr std::uint32_t crc32(std::string_view data) {
    std::uint32_t c = 0xFFFFFFFFU;
    for (char ch : data) c = kCrcTable[(c ^ static_cast<std::uint8_t>(ch)) & 0xFFU] ^ (c >> 8);
    return c ^ 0xFFFFFFFFU;
}
static_assert(crc32("123456789") == 0xCBF43926U);  // unit test at compile time

// ===== consteval: must run at compile time =====
consteval std::uint8_t checked_percent(int v) {
    if (v < 0 || v > 100) throw "percent out of range";  // reaching this stops compilation
    return static_cast<std::uint8_t>(v);
}

// ===== if constexpr: the branch not taken is not compiled =====
template <class T>
std::string to_json(const T& v) {
    if constexpr (std::is_same_v<T, bool>) {
        return v ? "true" : "false";
    } else if constexpr (std::is_arithmetic_v<T>) {
        return std::to_string(v);  // would not compile for a string
    } else {
        return "\"" + std::string(v) + "\"";
    }
}

// ===== Configuration as template parameters =====
template <std::size_t Shards>
struct ShardedIndex {
    static_assert(Shards > 0 && (Shards & (Shards - 1)) == 0, "Shards must be a power of two");
    static constexpr std::size_t shard_of(std::size_t hash) { return hash & (Shards - 1); }
};

int main() {
    println("crc32(\"hello\") = {:08x}", crc32("hello"));  // the same function at run time
    CHECK(crc32("hello") == 0x3610A686U);

    constexpr auto p = checked_percent(80);
    CHECK(p == 80);
    // checked_percent(120);  // error at compile time

    CHECK(to_json(true) == "true" && to_json(42) == "42" && to_json("hi") == "\"hi\"");
    static_assert(ShardedIndex<16>::shard_of(35) == 3);
}
