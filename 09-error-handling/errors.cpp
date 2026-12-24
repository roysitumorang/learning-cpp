#include <charconv>
#include <cstdint>
#include <expected>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// --- optional<T>: a value or nothing. Replaces the `v, ok` pair.
std::optional<std::string_view> after_prefix(std::string_view s, std::string_view prefix) {
    if (!s.starts_with(prefix)) return std::nullopt;
    return s.substr(prefix.size());
}

// --- expected<T, E>: a value or an error. Replaces the `v, err` pair.
enum class ParseError { Empty, NotANumber, OutOfRange };

constexpr std::string_view to_string(ParseError e) {
    switch (e) {
        case ParseError::Empty: return "empty input";
        case ParseError::NotANumber: return "not a number";
        case ParseError::OutOfRange: return "out of range";
    }
    return "unknown";
}

std::expected<std::uint16_t, ParseError> parse_port(std::string_view text) {
    if (text.empty()) return std::unexpected(ParseError::Empty);
    std::uint16_t port{};
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), port);
    if (ec == std::errc::result_out_of_range) return std::unexpected(ParseError::OutOfRange);
    if (ec != std::errc{} || end != text.data() + text.size())
        return std::unexpected(ParseError::NotANumber);
    if (port == 0) return std::unexpected(ParseError::OutOfRange);
    return port;
}

struct Address {
    std::string host;
    std::uint16_t port;
};

// The `if err != nil { return err }` shape.
std::expected<Address, ParseError> parse_address(std::string_view text) {
    const auto colon = text.rfind(':');
    if (colon == std::string_view::npos) return std::unexpected(ParseError::Empty);
    const auto port = parse_port(text.substr(colon + 1));
    if (!port) return std::unexpected(port.error());
    return Address{std::string(text.substr(0, colon)), *port};
}

// --- Exceptions: for failures the immediate caller cannot handle.
class ConfigError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;  // inherit its constructors
};

std::string require(const std::unordered_map<std::string, std::string>& env,
                    const std::string& key) {
    if (auto it = env.find(key); it != env.end()) return it->second;
    throw ConfigError("missing setting: " + key);
}

int main() {
    CHECK(after_prefix("Bearer abc", "Bearer ") == "abc");
    CHECK(!after_prefix("Basic abc", "Bearer ").has_value());
    CHECK(after_prefix("x", "y").value_or("default") == "default");

    for (std::string_view text : {"localhost:8080", "localhost:http", "localhost:70000", "x:"}) {
        if (const auto addr = parse_address(text)) {
            println("{:<16} -> host={} port={}", text, addr->host, addr->port);
        } else {
            println("{:<16} -> error: {}", text, to_string(addr.error()));
        }
    }
    CHECK(parse_address("h:1")->port == 1);
    CHECK(parse_address("h:70000").error() == ParseError::OutOfRange);

    // Chaining: each step runs only if the previous one succeeded.
    const auto next_port = parse_port("8080").transform([](std::uint16_t p) { return p + 1; });
    CHECK(next_port == 8081);

    bool caught = false;
    try {
        (void)require({{"HOST", "db"}}, "PORT");
    } catch (const ConfigError& e) {  // catch by const reference
        println("caught: {}", e.what());
        caught = true;
    }
    CHECK(caught);
}
