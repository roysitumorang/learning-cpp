cmake_minimum_required(VERSION 3.25)
project(learning_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # lets clangd (the C++ gopls) understand the project

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Example: -DSANITIZE=address,undefined   or   -DSANITIZE=thread
set(SANITIZE "" CACHE STRING "Comma-separated sanitizers to enable")

find_package(Threads REQUIRED)

# Settings shared by every example.
add_library(lc_common INTERFACE)
target_include_directories(lc_common INTERFACE common)
target_link_libraries(lc_common INTERFACE Threads::Threads)
target_compile_options(lc_common INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
target_compile_definitions(lc_common INTERFACE $<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS>)
if(SANITIZE)
  target_compile_options(lc_common INTERFACE
    -fsanitize=${SANITIZE} -fno-sanitize-recover=all -fno-omit-frame-pointer)
  target_link_options(lc_common INTERFACE -fsanitize=${SANITIZE})
endif()

# Replaces global operator new/delete with counting versions.
add_library(lc_alloc OBJECT common/alloc_counter.cpp)
target_link_libraries(lc_alloc PUBLIC lc_common)

enable_testing()

# example(<target> <source> [ALLOC])  -- ALLOC links the allocation counter
function(example name source)
  cmake_parse_arguments(ARG "ALLOC" "" "" ${ARGN})
  add_executable(${name} ${source})
  target_link_libraries(${name} PRIVATE lc_common)
  if(ARG_ALLOC)
    target_link_libraries(${name} PRIVATE lc_alloc)
  endif()
  add_test(NAME ${name} COMMAND ${name})
endfunction()

# Part 1: basics
example(ch01_hello       01-toolchain/hello.cpp)
target_sources(ch01_hello PRIVATE 01-toolchain/greeting.cpp)
example(ch02_types       02-types/types.cpp)
example(ch03_functions   03-functions/functions.cpp)
example(ch04_pointers    04-references-pointers/pointers.cpp)
example(ch05_classes     05-structs-classes/classes.cpp)
example(ch06_containers  06-strings-containers/containers.cpp)

# Part 2: core C++
example(ch07_raii        07-raii-ownership/raii.cpp)
example(ch08_move        08-move-semantics/move.cpp ALLOC)
example(ch09_errors      09-error-handling/errors.cpp)
example(ch10_interfaces  10-interfaces/interfaces.cpp)
example(ch11_templates   11-templates-concepts/templates.cpp)
example(ch12_ranges      12-lambdas-ranges/ranges.cpp ALLOC)

# Part 3: advanced
example(ch13_threads     13-concurrency/threads.cpp)
example(ch13_channel     13-concurrency/channel.cpp)
example(ch14_coroutines  14-coroutines/coroutines.cpp ALLOC)
example(ch15_constexpr   15-compile-time/constexpr.cpp)
example(ch16_bugs        16-undefined-behavior/bugs.cpp)
target_compile_options(ch16_bugs PRIVATE -w)  # the bugs are intentional

# Part 4: performance
example(ch17_measuring   17-measuring/measuring.cpp ALLOC)
example(ch18_cache       18-memory-cache/cache.cpp ALLOC)
example(ch19_allocs      19-minimum-allocations/allocs.cpp ALLOC)
example(ch20_allocators  20-allocators/allocators.cpp ALLOC)
example(ch21_cpu         21-cpu/cpu.cpp ALLOC)

# Capstone
example(ch22_test        22-capstone/test.cpp ALLOC)
foreach(tool gen naive fast)
  add_executable(ch22_${tool} 22-capstone/${tool}.cpp)
  target_link_libraries(ch22_${tool} PRIVATE lc_common)
endforeach()
target_link_libraries(ch22_naive PRIVATE lc_alloc)
target_link_libraries(ch22_fast PRIVATE lc_alloc)
