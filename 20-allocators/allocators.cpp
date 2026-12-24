#include <array>
#include <cstddef>
#include <map>
#include <memory_resource>
#include <string>
#include <string_view>
#include <vector>

#include "alloc_counter.hpp"
#include "arena.hpp"
#include "bench.hpp"
#include "check.hpp"

using lc::bench;
using lc::count_allocs;
using lc::do_not_optimize;
using lc::println;

struct AstNode {
    int value;
    AstNode* left = nullptr;
    AstNode* right = nullptr;
};

AstNode* build(Arena& arena, int depth) {
    if (depth == 0) return arena.create<AstNode>(1);
    return arena.create<AstNode>(depth, build(arena, depth - 1), build(arena, depth - 1));
}

// Typical request handling: build some temporary structures, use them, drop them.
std::size_t handle_request(std::pmr::memory_resource* mem) {
    std::pmr::map<int, std::pmr::string> headers(mem);
    for (int i = 0; i < 50; ++i) {
        // The map passes its allocator on to the strings inside it.
        headers.try_emplace(i, "a header value that is too long for the inline buffer");
    }
    std::pmr::vector<std::pmr::string> parts(mem);
    parts.reserve(50);
    for (const auto& [id, value] : headers) parts.emplace_back(value);
    return parts.size();
}

struct Connection {
    std::array<std::byte, 4096> buffer;
    int fd = -1;
};

int main() {
    // --- Hand-written arena
    Arena arena(64 * 1024);
    const auto tree = count_allocs([&] { do_not_optimize(build(arena, 8)); });
    println("511-node tree: {} allocations, {} bytes of arena", tree.count, arena.used());
    CHECK(tree.count == 0);
    arena.reset();  // frees the whole tree by setting one integer

    // --- pmr: standard containers on top of an arena
    alignas(std::max_align_t) std::array<std::byte, 32 * 1024> stack;
    const auto pmr = count_allocs([&] {
        // null_memory_resource as the fallback: overflowing throws instead of using the heap
        std::pmr::monotonic_buffer_resource mem(stack.data(), stack.size(),
                                                std::pmr::null_memory_resource());
        CHECK(handle_request(&mem) == 50);
    });
    println("request on a stack arena: {} allocations", pmr.count);
    CHECK(pmr.count == 0);

    println("-- one request");
    bench("default heap", [] { handle_request(std::pmr::new_delete_resource()); });
    bench("monotonic arena on the stack", [&] {
        std::pmr::monotonic_buffer_resource mem(stack.data(), stack.size());
        handle_request(&mem);
    });
    std::pmr::unsynchronized_pool_resource pool_resource;  // reuses freed blocks by size
    bench("pool resource", [&] { handle_request(&pool_resource); });

    // --- Object pool with automatic return
    Pool<Connection> pool(2);
    const auto pooled = count_allocs([&] {
        for (int i = 0; i < 1000; ++i) {
            auto conn = pool.try_get();
            conn->fd = i;
        }  // conn returns to the pool here
    });
    CHECK(pooled.count == 0);
    auto c1 = pool.try_get();
    auto c2 = pool.try_get();
    CHECK(c1 && c2 && !pool.try_get());
    println("1000 pooled connections: {} allocations", pooled.count);
}
