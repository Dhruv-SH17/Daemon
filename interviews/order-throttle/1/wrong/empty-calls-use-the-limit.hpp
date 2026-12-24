#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>

class Throttle {
public:
    Throttle(std::size_t limit, std::int64_t window) : limit_(limit), window_(window) {}

    void push(std::uint64_t order) { waiting_.push_back(order); }

    std::optional<std::uint64_t> next(std::int64_t now) {
        if (!allowed(now)) return std::nullopt;
        sent_.push_back(now);
        if (waiting_.empty()) return std::nullopt;
        const std::uint64_t order = waiting_.front();
        waiting_.pop_front();
        return order;
    }

    std::size_t waiting() const { return waiting_.size(); }

private:
    bool allowed(std::int64_t now) {
        while (!sent_.empty() && now - sent_.front() >= window_) sent_.pop_front();
        return sent_.size() < limit_;
    }

    std::size_t limit_;
    std::int64_t window_;
    std::deque<std::uint64_t> waiting_;
    std::deque<std::int64_t> sent_;  // when each message that still counts was sent
};
