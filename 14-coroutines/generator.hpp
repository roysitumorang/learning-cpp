// A small lazy generator. C++23 has std::generator in <generator>, but GCC
// ships it from version 14 on; writing one shows how coroutines work.
#pragma once

#include <coroutine>
#include <exception>
#include <iterator>
#include <memory>
#include <utility>

template <class T>
class Generator {
  public:
    // The compiler looks for this nested type to learn how the coroutine behaves.
    struct promise_type {
        const T* current = nullptr;
        std::exception_ptr error;

        Generator get_return_object() { return Generator(Handle::from_promise(*this)); }
        std::suspend_always initial_suspend() noexcept { return {}; }  // start lazily
        std::suspend_always final_suspend() noexcept { return {}; }    // keep the frame for us
        std::suspend_always yield_value(const T& value) noexcept {
            current = std::addressof(value);  // valid while the coroutine is suspended
            return {};
        }
        void return_void() noexcept {}
        void unhandled_exception() noexcept { error = std::current_exception(); }
    };
    using Handle = std::coroutine_handle<promise_type>;

    Generator(Generator&& other) noexcept : handle_(std::exchange(other.handle_, {})) {}
    Generator& operator=(Generator other) noexcept {
        std::swap(handle_, other.handle_);
        return *this;
    }
    ~Generator() {
        if (handle_) handle_.destroy();  // frees the frame, even if it never finished
    }

    // Just enough of an iterator for range-for.
    struct Iterator {
        Handle handle;
        const T& operator*() const { return *handle.promise().current; }
        Iterator& operator++() {
            advance(handle);
            return *this;
        }
        bool operator==(std::default_sentinel_t) const { return handle.done(); }
    };
    Iterator begin() {
        advance(handle_);
        return {handle_};
    }
    std::default_sentinel_t end() const { return {}; }

  private:
    explicit Generator(Handle h) : handle_(h) {}

    static void advance(Handle h) {
        h.resume();
        if (h.promise().error) std::rethrow_exception(h.promise().error);
    }

    Handle handle_;
};
