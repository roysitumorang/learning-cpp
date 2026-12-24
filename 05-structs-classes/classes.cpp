#include <compare>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// struct: plain data, everything public. No invariants to protect.
struct Point {
    int x{};
    int y{};

    // The compiler writes ==, !=, <, <=, >, >= for you, comparing field by field.
    auto operator<=>(const Point&) const = default;

    // Operator overloading: use it only where the meaning is obvious.
    friend Point operator+(Point a, Point b) { return {a.x + b.x, a.y + b.y}; }
};

// class: private by default. Use it when some states are invalid.
class Account {
  public:
    // explicit stops an int64 from silently converting into an Account.
    explicit Account(std::string owner, std::int64_t cents = 0)
        : owner_(std::move(owner)), cents_(cents) {  // member initializer list
        if (cents < 0) throw std::invalid_argument("negative opening balance");
    }

    void deposit(std::int64_t cents) { cents_ += cents; }

    [[nodiscard]] bool withdraw(std::int64_t cents) {
        if (cents > cents_) return false;
        cents_ -= cents;
        return true;
    }

    // const after the signature: this method does not modify the object.
    // It is the only kind you can call on a const Account.
    std::int64_t balance() const { return cents_; }
    std::string_view owner() const { return owner_; }

    // static: belongs to the class, not to an object.
    static Account from_whole_units(std::string owner, std::int64_t units) {
        return Account(std::move(owner), units * 100);
    }

  private:
    std::string owner_;
    std::int64_t cents_;
};

// The destructor runs at the end of the scope, automatically.
class Tracer {
  public:
    Tracer(std::string_view name, std::string& log) : name_(name), log_(log) {
        log_ += std::format("+{} ", name_);
    }
    ~Tracer() { log_ += std::format("-{} ", name_); }

    Tracer(const Tracer&) = delete;  // forbid copying
    Tracer& operator=(const Tracer&) = delete;

  private:
    std::string_view name_;
    std::string& log_;
};

int main() {
    const Point p{1, 2};
    CHECK(p == Point{1, 2} && p < Point{1, 3} && p + Point{1, 1} == Point{2, 3});

    Account acc = Account::from_whole_units("ana", 5);
    acc.deposit(50);
    CHECK(acc.withdraw(100) && !acc.withdraw(1'000'000));
    println("{} has {} cents", acc.owner(), acc.balance());
    CHECK(acc.balance() == 450);

    const Account& view = acc;  // a read-only view
    CHECK(view.balance() == 450);
    // view.deposit(1);         // error: deposit is not a const method

    // Construction order top to bottom, destruction in reverse: like defer, per scope.
    std::string log;
    {
        Tracer a{"a", log};
        Tracer b{"b", log};
    }
    println("{}", log);
    CHECK(log == "+a +b -b -a ");
}
