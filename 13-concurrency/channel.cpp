#include "channel.hpp"

#include <cstdint>
#include <thread>
#include <vector>

#include "check.hpp"
#include "print.hpp"

// The classic Go worker pool: jobs channel in, results channel out.
int main() {
    constexpr int kJobs = 1000;
    constexpr int kWorkers = 4;

    // Declared before the threads: destroyed after them, so workers never see a dead channel.
    Channel<int> jobs(16);
    Channel<std::int64_t> results(16);

    std::vector<std::jthread> workers;
    workers.reserve(kWorkers);
    for (int i = 0; i < kWorkers; ++i) {
        workers.emplace_back([&jobs, &results] {
            while (auto job = jobs.recv()) {  // for job := range jobs
                results.send(std::int64_t{*job} * *job);
            }
        });
    }

    std::jthread producer([&jobs] {
        for (int i = 1; i <= kJobs; ++i) jobs.send(i);
        jobs.close();
    });

    std::int64_t sum = 0;
    for (int i = 0; i < kJobs; ++i) sum += results.recv().value();

    lc::println("sum of squares = {}", sum);
    CHECK(sum == 333'833'500);

    results.close();
    CHECK(!results.recv().has_value());
    CHECK(!results.send(1));
}
