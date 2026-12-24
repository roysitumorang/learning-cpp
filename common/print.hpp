// println() for this tutorial. C++23 has std::println in <print>, but GCC only
// ships it from version 14, so fall back to std::format + fwrite.
#pragma once

#include <cstdio>
#include <format>
#include <string>
#include <utility>
#if __has_include(<print>)
#include <print>
#endif

namespace lc {

#if defined(__cpp_lib_print)
using std::println;
#else
template <class... Args>
void println(std::format_string<Args...> fmt, Args&&... args) {
    std::string line = std::format(fmt, std::forward<Args>(args)...);
    line.push_back('\n');
    std::fwrite(line.data(), 1, line.size(), stdout);
}
#endif

}  // namespace lc
