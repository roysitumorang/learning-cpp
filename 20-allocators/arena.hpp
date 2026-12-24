// Two small allocators written by hand, to show there is no magic inside.
#pragma once

#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

// Bump allocator: allocation is "round up and add". Everything is freed at once.
class Arena {
  public:
    explicit Arena(std::size_t capacity)
        : storage_(std::make_unique_for_overwrite<std::byte[]>(capacity)), capacity_(capacity) {}

    // The arena never runs destructors, so accept only types that do not need one.
    template <class T, class... Args>
        requires std::is_trivially_destructible_v<T>
    T* create(Args&&... args) {
        void* p = storage_.get() + used_;
        std::size_t space = capacity_ - used_;
        if (!std::align(alignof(T), sizeof(T), p, space)) throw std::bad_alloc{};
        used_ = capacity_ - space + sizeof(T);
        return ::new (p) T{std::forward<Args>(args)...};  // placement new: build at address p
    }

    void reset() noexcept { used_ = 0; }  // invalidates every pointer handed out
    std::size_t used() const noexcept { return used_; }

  private:
    std::unique_ptr<std::byte[]> storage_;
    std::size_t capacity_;
    std::size_t used_ = 0;
};

// Object pool, like sync.Pool but single-threaded and never emptied behind your back.
// The pool must outlive the handles it gives out.
template <class T>
class Pool {
  public:
    struct Return {
        Pool* pool;
        void operator()(T* obj) const noexcept { pool->put(obj); }
    };
    using Handle = std::unique_ptr<T, Return>;  // goes back to the pool automatically

    explicit Pool(std::size_t size) : objects_(size) {
        free_.reserve(size);
        for (auto& obj : objects_) free_.push_back(&obj);
    }
    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;

    // Null when the pool is empty: the caller decides whether to wait or shed load.
    Handle try_get() noexcept {
        if (free_.empty()) return Handle(nullptr, Return{this});
        T* obj = free_.back();
        free_.pop_back();
        return Handle(obj, Return{this});
    }

  private:
    void put(T* obj) noexcept { free_.push_back(obj); }  // capacity reserved: cannot allocate

    std::vector<T> objects_;
    std::vector<T*> free_;
};
