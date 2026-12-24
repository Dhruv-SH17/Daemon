#pragma once
#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

template <class T>
concept LogArg = std::integral<T> || std::same_as<T, double>;

class AsyncLogger {
public:
    using Sink = std::function<void(std::string_view line)>;

    // formats[id] is the text for format id. capacity is a power of two, at least 2.
    AsyncLogger(std::vector<std::string> formats, std::size_t capacity, Sink sink) {
        // TODO: start the background thread
        (void)formats;
        (void)capacity;
        (void)sink;
    }

    // Writes everything that was accepted, then stops the background thread.
    ~AsyncLogger() {
        // TODO
    }
    AsyncLogger(const AsyncLogger&) = delete;
    AsyncLogger& operator=(const AsyncLogger&) = delete;

    // Any thread. Returns false if the ring was full and the record was dropped.
    template <LogArg... Args>
        requires(sizeof...(Args) <= 4)
    bool log(std::uint64_t timestamp, std::uint32_t format, Args... args) noexcept {
        // TODO
        (void)timestamp;
        (void)format;
        ((void)args, ...);
        return false;
    }

    // Any thread. Waits until everything accepted before this call has been through the sink.
    void flush() {
        // TODO
    }

    // The number of records dropped so far.
    std::uint64_t dropped() const noexcept {
        // TODO
        return 0;
    }

private:
    // TODO
};
