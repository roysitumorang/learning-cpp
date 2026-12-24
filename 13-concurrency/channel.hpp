// A bounded, closable channel, like make(chan T, capacity).
#pragma once

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

template <class T>
class Channel {
  public:
    explicit Channel(std::size_t capacity) : ring_(capacity) {  // the only allocation
        if (capacity == 0) throw std::invalid_argument("capacity must be at least 1");
    }

    // Blocks while full. Returns false if the channel is closed (Go would panic).
    bool send(T value) {
        {
            std::unique_lock lock(mu_);
            // The predicate is rechecked after every wake-up: waits may wake for no reason.
            not_full_.wait(lock, [this] { return size_ < ring_.size() || closed_; });
            if (closed_) return false;
            ring_[(head_ + size_) % ring_.size()] = std::move(value);
            ++size_;
        }  // unlock first, so the woken thread does not block on the mutex at once
        not_empty_.notify_one();
        return true;
    }

    // Blocks while empty. Returns nullopt once closed and drained: `v, ok := <-ch`.
    std::optional<T> recv() {
        std::optional<T> out;
        {
            std::unique_lock lock(mu_);
            not_empty_.wait(lock, [this] { return size_ > 0 || closed_; });
            if (size_ == 0) return std::nullopt;
            out.emplace(std::move(ring_[head_]));
            head_ = (head_ + 1) % ring_.size();
            --size_;
        }
        not_full_.notify_one();
        return out;
    }

    void close() {
        {
            std::scoped_lock lock(mu_);
            closed_ = true;
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

  private:
    std::mutex mu_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
    std::vector<T> ring_;
    std::size_t head_ = 0;
    std::size_t size_ = 0;
    bool closed_ = false;
};
