#include <atomic>
#include <chrono>
#include <future>
#include <latch>
#include <mutex>
#include <numeric>
#include <shared_mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "check.hpp"
#include "print.hpp"

using lc::println;
using namespace std::chrono_literals;

// The mutex sits beside the data it protects, and both are private.
class Counters {
  public:
    void add(const std::string& key, int n) {
        std::scoped_lock lock(mu_);  // unlocks at the end of the scope: no defer needed
        values_[key] += n;
    }
    int get(const std::string& key) const {
        std::shared_lock lock(mu_);  // RLock: many readers at once
        auto it = values_.find(key);
        return it == values_.end() ? 0 : it->second;
    }

  private:
    mutable std::shared_mutex mu_;  // mutable: lockable inside const methods
    std::unordered_map<std::string, int> values_;
};

int main() {
    // --- jthread joins in its destructor, so the block acts as a WaitGroup
    Counters counters;
    {
        std::vector<std::jthread> workers;
        for (int i = 0; i < 4; ++i) {
            workers.emplace_back([&counters] {
                for (int n = 0; n < 1000; ++n) counters.add("hits", 1);
            });
        }
    }  // all four joined here
    CHECK(counters.get("hits") == 4000);

    // --- atomic for a single number
    std::atomic<int> done{0};
    {
        std::vector<std::jthread> workers;
        for (int i = 0; i < 4; ++i)
            workers.emplace_back([&done] { done.fetch_add(1, std::memory_order_relaxed); });
    }
    CHECK(done.load() == 4);

    // --- Cancellation: stop_token plays the role of ctx.Done()
    std::atomic<int> ticks{0};
    std::jthread ticker([&ticks](std::stop_token stop) {
        while (!stop.stop_requested()) {
            ticks.fetch_add(1);
            std::this_thread::sleep_for(1ms);
        }
    });
    while (ticks.load() < 3) std::this_thread::yield();
    ticker.request_stop();  // the destructor would also do this
    ticker.join();
    println("ticker stopped after {} ticks", ticks.load());

    // --- latch: wait until N things have happened
    std::latch ready(2);
    {
        std::jthread a([&] { ready.count_down(); });
        std::jthread b([&] { ready.count_down(); });
        ready.wait();
    }

    // --- Split the work: each thread writes only its own result, so no locks
    std::vector<int> data(100'000);
    std::iota(data.begin(), data.end(), 1);
    const auto middle = data.begin() + 50'000;
    // async returns a future; get() waits, and rethrows an exception from the task
    auto left = std::async(std::launch::async,
                           [&] { return std::accumulate(data.begin(), middle, std::int64_t{0}); });
    const auto right = std::accumulate(middle, data.end(), std::int64_t{0});
    const auto sum = left.get() + right;
    println("sum = {}", sum);
    CHECK(sum == 5'000'050'000);
}
