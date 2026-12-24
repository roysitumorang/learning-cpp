#include <array>
#include <concepts>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// --- Function template. func Max[T cmp.Ordered](a, b T) T
template <class T>
    requires std::totally_ordered<T>
constexpr const T& max_of(const T& a, const T& b) {
    return b > a ? b : a;
}

// --- Abbreviated form: `auto` parameters make this a template too
constexpr auto add(std::integral auto a, std::integral auto b) { return a + b; }

// --- Higher-order function: the callable's exact type is known, so it can be inlined
template <class T, std::predicate<const T&> Pred>
std::vector<T> filter(const std::vector<T>& in, Pred keep) {
    std::vector<T> out;
    for (const auto& v : in)
        if (keep(v)) out.push_back(v);
    return out;
}

// --- Class template with a value parameter: capacity is part of the type.
// All storage is inside the object, so it never touches the heap.
template <class T, std::size_t N>
    requires std::default_initializable<T>
class RingBuffer {
  public:
    // Forwarding reference: accepts lvalues (copied) and rvalues (moved).
    template <class U>
        requires std::assignable_from<T&, U&&>
    bool push(U&& value) {
        if (size_ == N) return false;
        items_[(head_ + size_) % N] = std::forward<U>(value);
        ++size_;
        return true;
    }

    std::optional<T> pop() {
        if (size_ == 0) return std::nullopt;
        T out = std::move(items_[head_]);
        head_ = (head_ + 1) % N;
        --size_;
        return out;
    }

    std::size_t size() const { return size_; }
    static constexpr std::size_t capacity() { return N; }

  private:
    std::array<T, N> items_{};
    std::size_t head_ = 0;
    std::size_t size_ = 0;
};

// --- Variadic template: any number of arguments, expanded by the compiler
template <class... Ts>
constexpr auto sum(Ts... values) {
    return (values + ... + 0);  // fold expression
}

int main() {
    static_assert(max_of(3, 7) == 7);
    CHECK(max_of<std::string>("a", "b") == "b");
    static_assert(add(1, 2L) == 3);
    // add(1.5, 2);  // error: constraints not satisfied

    const auto even = filter(std::vector{1, 2, 3, 4}, [](int v) { return v % 2 == 0; });
    CHECK(even == std::vector{2, 4});

    RingBuffer<std::string, 2> ring;
    CHECK(ring.push("a") && ring.push(std::string("b")) && !ring.push("c"));
    CHECK(ring.pop() == "a" && ring.pop() == "b" && !ring.pop());
    println("RingBuffer<int, 8> takes {} bytes, all inline", sizeof(RingBuffer<int, 8>));

    static_assert(sum(1, 2, 3) == 6 && sum() == 0);
}
