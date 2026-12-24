#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <list>
#include <optional>
#include <unordered_map>

enum class Kind { New, Replace, Cancel };

struct Message {
    Kind kind;
    std::uint64_t order;
    std::int64_t price;  // 0 for a cancel
    bool operator==(const Message&) const = default;
};

class Throttle {
public:
    Throttle(std::size_t limit, std::int64_t window) : limit_(limit), window_(window) {}

    void push(std::uint64_t order, std::int64_t price) { queue({Kind::New, order, price}); }

    void replace(std::uint64_t order, std::int64_t price) {
        if (const auto it = place_.find(order); it != place_.end()) {
            it->second->price = price;
            orders_.splice(orders_.end(), orders_, it->second);
        }
        else queue({Kind::Replace, order, price});
    }

    bool cancel(std::uint64_t order) {
        if (const auto it = place_.find(order); it != place_.end()) {
            const Kind kind = it->second->kind;
            orders_.erase(it->second);
            place_.erase(it);
            if (kind == Kind::New) return false;  // the exchange never heard of it
        }
        cancels_.push_back(order);
        return true;
    }

    std::optional<Message> next(std::int64_t now) {
        if (waiting() == 0 || !allowed(now)) return std::nullopt;
        sent_.push_back(now);
        if (!cancels_.empty()) {
            const Message m{Kind::Cancel, cancels_.front(), 0};
            cancels_.pop_front();
            return m;
        }
        const Message m = orders_.front();
        place_.erase(m.order);
        orders_.pop_front();
        return m;
    }

    std::size_t waiting() const { return cancels_.size() + orders_.size(); }

private:
    void queue(const Message& m) { place_[m.order] = orders_.insert(orders_.end(), m); }

    bool allowed(std::int64_t now) {
        while (!sent_.empty() && now - sent_.front() >= window_) sent_.pop_front();
        return sent_.size() < limit_;
    }

    std::size_t limit_;
    std::int64_t window_;
    std::deque<std::uint64_t> cancels_;
    std::list<Message> orders_;  // new orders and replaces, oldest first, with at most one for each order
    std::unordered_map<std::uint64_t, std::list<Message>::iterator> place_;  // where each one is
    std::deque<std::int64_t> sent_;  // when each message that still counts was sent
};
