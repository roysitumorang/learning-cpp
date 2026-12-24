#include "greeting.hpp"

#include <format>

namespace {
// An unnamed namespace makes a name private to this file,
// like an unexported identifier in a one-file Go package.
constexpr std::string_view kPrefix = "Hello";
}  // namespace

namespace greeting {

std::string make(std::string_view name) { return std::format("{}, {}!", kPrefix, name); }

}  // namespace greeting
