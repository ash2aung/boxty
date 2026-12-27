#pragma once
#include <coroutine>
#include <exception>
#include <utility>

// co_yield Pause{} waits for the next time the game moves on
struct Pause {};

// A game's rules pause while they wait for a player or a timer. Each rule that can pause runs as
// one of these: resume() carries on until the next pause, and returns true once it has finished.
// Everything happens on the server's single thread.
class [[nodiscard]] Task {
public:
    struct promise_type {
        std::exception_ptr error;

        Task get_return_object() { return Task(std::coroutine_handle<promise_type>::from_promise(*this)); }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        std::suspend_always yield_value(Pause) noexcept { return {}; }
        void return_void() noexcept {}
        void unhandled_exception() noexcept { error = std::current_exception(); }
    };

    Task() = default;
    Task(Task&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}
    Task& operator=(Task&& other) noexcept {
        if (this != &other) {
            if (handle_) handle_.destroy();
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }
    ~Task() { if (handle_) handle_.destroy(); }

    bool resume() {
        if (!handle_ || handle_.done()) return true;
        handle_.resume();
        if (auto error = std::exchange(handle_.promise().error, nullptr)) std::rethrow_exception(error);
        return handle_.done();
    }

private:
    explicit Task(std::coroutine_handle<promise_type> handle) : handle_(handle) {}
    std::coroutine_handle<promise_type> handle_ = nullptr;
};
