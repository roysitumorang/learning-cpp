#include <concepts>
#include <functional>
#include <memory>
#include <numbers>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// ===== 1. Virtual functions: runtime polymorphism, an explicit interface =====
class Notifier {
  public:
    virtual ~Notifier() = default;                    // required: we delete through a base pointer
    virtual bool send(std::string_view message) = 0;  // = 0 means "no implementation here"
};

class EmailNotifier final : public Notifier {
  public:
    explicit EmailNotifier(std::string address) : address_(std::move(address)) {}
    bool send(std::string_view message) override {  // override: the compiler checks it matches
        println("email to {}: {}", address_, message);
        return true;
    }

  private:
    std::string address_;
};

class FakeNotifier final : public Notifier {
  public:
    std::vector<std::string> sent;
    bool send(std::string_view message) override {
        sent.emplace_back(message);
        return true;
    }
};

// ===== 2. Concepts: compile-time polymorphism, satisfied implicitly as in Go =====
template <class T>
concept Shape = requires(const T& s) {
    { s.area() } -> std::convertible_to<double>;
};

struct Circle {  // never mentions Shape
    double r;
    double area() const { return std::numbers::pi * r * r; }
};
struct Rect {
    double w, h;
    double area() const { return w * h; }
};
static_assert(Shape<Circle> && Shape<Rect> && !Shape<int>);

double twice_the_area(const Shape auto& s) { return 2 * s.area(); }

// ===== 3. variant: a closed set of types, stored inline =====
using AnyShape = std::variant<Circle, Rect>;

double total_area(const std::vector<AnyShape>& shapes) {
    double total = 0;
    for (const auto& shape : shapes) {
        total += std::visit([](const auto& s) { return s.area(); }, shape);
    }
    return total;
}

// A type switch: `overloaded` merges several lambdas into one visitor.
template <class... Fs>
struct overloaded : Fs... {
    using Fs::operator()...;
};

std::string describe(const AnyShape& shape) {
    return std::visit(overloaded{
                          [](const Circle& c) { return std::format("circle r={}", c.r); },
                          [](const Rect& r) { return std::format("rect {}x{}", r.w, r.h); },
                      },
                      shape);  // forgetting a type is a compile error
}

// ===== 4. std::function: any callable with this signature =====
int apply(const std::function<int(int)>& fn, int v) { return fn(v); }

int main() {
    std::vector<std::unique_ptr<Notifier>> channels;
    channels.push_back(std::make_unique<EmailNotifier>("ops@example.com"));
    channels.push_back(std::make_unique<FakeNotifier>());
    for (const auto& c : channels) CHECK(c->send("deploy finished"));

    // dynamic_cast is the type assertion: null when the type does not match.
    CHECK(dynamic_cast<EmailNotifier*>(channels[1].get()) == nullptr);
    CHECK(dynamic_cast<FakeNotifier*>(channels[1].get())->sent.size() == 1);

    CHECK(twice_the_area(Rect{2, 3}) == 12);

    const std::vector<AnyShape> shapes{Circle{1}, Rect{2, 3}};
    println("total area {:.2f}: {}, {}", total_area(shapes), describe(shapes[0]),
            describe(shapes[1]));
    CHECK(describe(shapes[1]) == "rect 2x3");

    // Copying a variant copies the value. There is no pointer behind it.
    static_assert(sizeof(AnyShape) == sizeof(Rect) + 8);

    int offset = 10;
    ++offset;
    CHECK(apply([offset](int v) { return v + offset; }, 1) == 12);
}
