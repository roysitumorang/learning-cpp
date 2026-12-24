// A header declares what other files may use. It is C++'s export list.
#pragma once  // include this file at most once per translation unit

#include <string>
#include <string_view>

namespace greeting {

// Declaration: name and signature only. The body lives in greeting.cpp.
std::string make(std::string_view name);

}  // namespace greeting
