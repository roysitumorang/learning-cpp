#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "alloc_counter.hpp"
#include "check.hpp"
#include "print.hpp"

using lc::count_allocs;
using lc::println;

// A type that manages memory by hand, to show the "rule of five".
// In real code use std::vector and write none of these functions.
class Buffer {
  public:
    explicit Buffer(std::size_t size) : data_(new std::uint8_t[size]{}), size_(size) {}

    ~Buffer() { delete[] data_; }

    // Copy: allocate and duplicate the bytes.
    Buffer(const Buffer& other) : data_(new std::uint8_t[other.size_]), size_(other.size_) {
        std::copy_n(other.data_, size_, data_);
    }

    // Move: take the pointer and leave the source empty. No allocation.
    Buffer(Buffer&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)), size_(std::exchange(other.size_, 0)) {}

    // One assignment operator for both: the parameter is copied or moved into.
    Buffer& operator=(Buffer other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        return *this;
    }

    std::size_t size() const { return size_; }

  private:
    std::uint8_t* data_;
    std::size_t size_;
};

Buffer make_buffer() {
    Buffer b(1024);
    return b;  // do not write std::move here: the compiler builds b in the caller's storage
}

// "Sink" parameter: take by value, then move into place.
class Session {
  public:
    explicit Session(std::string token) : token_(std::move(token)) {}
    const std::string& token() const { return token_; }

  private:
    std::string token_;
};

// Identical types, except that one forgets noexcept on its move constructor.
template <bool NoexceptMove>
struct Item {
    std::string text = std::string(100, 'x');  // long enough to live on the heap
    Item() = default;
    Item(const Item&) = default;
    Item(Item&& o) noexcept(NoexceptMove) : text(std::move(o.text)) {}
    Item& operator=(const Item&) = default;
    Item& operator=(Item&&) = default;
};

template <bool NoexceptMove>
std::size_t allocations_when_growing() {
    std::vector<Item<NoexceptMove>> v(100);
    return count_allocs([&] { v.reserve(200); }).count;  // must relocate 100 items
}

int main() {
    CHECK(count_allocs([] { Buffer b = make_buffer(); }).count <= 1);

    Buffer a(1024);
    const auto copy = count_allocs([&] { Buffer b = a; });
    const auto move = count_allocs([&] { Buffer b = std::move(a); });
    println("copy: {} allocation(s), move: {}", copy.count, move.count);
    CHECK(copy.count == 1 && move.count == 0);
    a = Buffer(16);  // a moved-from object can be assigned a new value
    CHECK(a.size() == 16);

    // --- Sink parameters: the caller decides between copying and moving
    std::string token(64, 't');
    const auto copied = count_allocs([&] { Session s(token); });            // keeps token
    const auto moved = count_allocs([&] { Session s(std::move(token)); });  // gives it away
    println("sink copy: {}, sink move: {}", copied.count, moved.count);
    CHECK(copied.count == 1 && moved.count == 0);

    // --- vector only moves elements while growing if the move cannot throw
    const auto with = allocations_when_growing<true>();
    const auto without = allocations_when_growing<false>();
    println("grow 100 items: noexcept move = {} allocations, throwing move = {}", with, without);
    CHECK(with == 1 && without == 101);

    // --- std::move on a const object silently copies. GCC warns; silenced here for the demo.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wredundant-move"
    const std::string fixed(64, 'c');
    const auto sneaky = count_allocs([&] { std::string s = std::move(fixed); });
#pragma GCC diagnostic pop
    CHECK(sneaky.count == 1);
}
