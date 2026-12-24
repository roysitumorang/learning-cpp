#include <array>
#include <memory>
#include <string>
#include <vector>

#include "check.hpp"
#include "print.hpp"

using lc::println;

struct User {
    std::string name;
    int age{};
};

void birthday(User& u) { ++u.age; }                        // reference: never null
bool is_adult(const User& u) { return u.age >= 18; }       // read-only view, no copy
int age_or_zero(const User* u) { return u ? u->age : 0; }  // pointer: may be null

// Returning by value is correct and cheap: the object is built in the caller's storage.
User make_user(std::string name) { return User{.name = std::move(name), .age = 17}; }

int main() {
    // --- Assignment copies the whole object, like a Go struct...
    User a = make_user("ana");
    User b = a;
    b.name = "budi";
    CHECK(a.name == "ana");

    // ...but it also deep-copies containers. In Go, w := v would share the array.
    std::vector<int> v{1, 2, 3};
    auto w = v;
    w[0] = 99;
    CHECK(v[0] == 1);

    // --- References are aliases
    User& ref = a;
    birthday(ref);
    CHECK(a.age == 18 && is_adult(a));

    // --- Pointers hold an address and can be null or reseated
    const User* p = &a;
    CHECK(p->age == 18 && age_or_zero(p) == 18);
    p = nullptr;
    CHECK(age_or_zero(p) == 0);

    // --- Where objects live
    std::array<int, 4> on_stack{};             // stack, freed at the closing brace
    auto on_heap = std::make_unique<User>(a);  // heap, freed when on_heap is destroyed
    on_heap->name = "heap";
    std::vector<int> numbers(1000);  // the vector header is on the stack, elements on the heap
    println("sizeof: array={} unique_ptr={} vector={} elements={}", sizeof on_stack, sizeof on_heap,
            sizeof numbers, numbers.size());

    // --- Growing a vector can move its elements, so old addresses die.
    // Keep an index, not a pointer or reference, across push_back.
    std::vector<User> users{{"x", 1}};
    const std::size_t first = 0;
    users.push_back({"y", 2});
    CHECK(users[first].name == "x");

    // --- Scope decides lifetime
    {
        User temporary{"t", 1};
        p = &temporary;
        CHECK(p->age == 1);  // fine: temporary is still alive
    }
    p = nullptr;  // temporary is gone; p would dangle, so clear it
}
