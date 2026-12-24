#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <list>
#include <optional>
#include <unordered_map>

enum class Kind { New, Cancel };

struct Message {
    Kind kind;
    std::uint64_t order;
    bool operator==(const Message&) const = default;
};

class Throttle {
public:
    Throttle(std::size_t limit, std::int64_t window) : limit_(limit), window_(window) {}

    void push(std::uint64_t order) { place_[order] = orders_.insert(orders_.end(), order); }

    bool cancel(std::uint64_t order) {
        if (const auto it = std::find(orders_.begin(), orders_.end(), order); it != orders_.end()) {  // the exchange never heard of it
            orders_.erase(it);
            place_.erase(order);
            return false;
        }
        cancels_.push_back(order);
        return true;
    }

    std::optional<Message> next(std::int64_t now) {
        if (waiting() == 0 || !allowed(now)) return std::nullopt;
        sent_.push_back(now);
        if (!cancels_.empty()) {
            const Message m{Kind::Cancel, cancels_.front()};
            cancels_.pop_front();
            return m;
        }
        const Message m{Kind::New, orders_.front()};
        place_.erase(m.order);
        orders_.pop_front();
        return m;
    }

    std::size_t waiting() const { return cancels_.size() + orders_.size(); }

private:
    bool allowed(std::int64_t now) {
        while (!sent_.empty() && now - sent_.front() >= window_) sent_.pop_front();
        return sent_.size() < limit_;
    }

    std::size_t limit_;
    std::int64_t window_;
    std::deque<std::uint64_t> cancels_;
    std::list<std::uint64_t> orders_;  // new orders, oldest first
    std::unordered_map<std::uint64_t, std::list<std::uint64_t>::iterator> place_;  // where each one is
    std::deque<std::int64_t> sent_;  // when each message that still counts was sent
};
