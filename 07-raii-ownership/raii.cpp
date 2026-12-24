#include <cstdio>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "check.hpp"
#include "print.hpp"

using lc::println;

// --- A resource handle. The deleter runs when the unique_ptr is destroyed.
struct FileCloser {
    void operator()(std::FILE* f) const noexcept { std::fclose(f); }
};
using File = std::unique_ptr<std::FILE, FileCloser>;  // same size as a raw FILE*

File open_file(const std::string& path, const char* mode) {
    File f(std::fopen(path.c_str(), mode));
    if (!f) throw std::runtime_error("cannot open " + path);
    return f;  // ownership moves to the caller
}

// --- A minimal `defer` for one-off cleanup.
template <class F>
class Defer {
  public:
    explicit Defer(F fn) : fn_(std::move(fn)) {}
    ~Defer() { fn_(); }
    Defer(const Defer&) = delete;
    Defer& operator=(const Defer&) = delete;

  private:
    F fn_;
};

// --- Unique ownership: a parent owns its children.
// Rule of zero: every member cleans up after itself, so Node declares no destructor.
struct Node {
    std::string name;
    std::vector<std::unique_ptr<Node>> children;
    Node* parent = nullptr;  // raw pointer = "I look at it, I do not own it"

    Node& add(std::string child_name) {
        auto child = std::make_unique<Node>();
        child->name = std::move(child_name);
        child->parent = this;
        children.push_back(std::move(child));
        return *children.back();
    }
};

int main() {
    const std::string path =
        (std::filesystem::temp_directory_path() / "learning_cpp_raii.txt").string();
    Defer remove_file([&] { std::filesystem::remove(path); });

    {
        File out = open_file(path, "w");
        std::fputs("written with RAII", out.get());
    }  // closed here, on every path out of the scope, including exceptions

    {
        File in = open_file(path, "r");
        char buf[64]{};
        CHECK(std::fgets(buf, sizeof buf, in.get()) != nullptr);
        println("{}", buf);
    }

    // --- unique_ptr can be moved but not copied
    auto a = std::make_unique<int>(7);
    // auto b = a;            // error: copying would create two owners
    auto b = std::move(a);  // a is now null
    CHECK(a == nullptr && *b == 7);

    Node root{.name = "root", .children = {}};
    Node& leaf = root.add("src").add("main.cpp");
    CHECK(leaf.parent->name == "src" && leaf.parent->parent == &root);

    // --- shared_ptr: reference-counted ownership
    auto config = std::make_shared<const std::string>("debug=1");
    CHECK(config.use_count() == 1);
    {
        auto other = config;  // atomic increment, not a copy of the string
        CHECK(config.use_count() == 2);
    }
    CHECK(config.use_count() == 1);

    // --- weak_ptr observes without keeping alive (breaks reference cycles)
    std::weak_ptr<const std::string> cache = config;
    CHECK(cache.lock() != nullptr);
    config.reset();
    CHECK(cache.lock() == nullptr);  // the object is gone, and we can tell
}
