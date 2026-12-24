#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

struct Message { std::uint64_t seq; std::int64_t value; };
struct Gap { std::uint64_t first, last; };

class Sequencer {
public:
    Message publish(std::int64_t value) {
        log_.push_back({log_.size() + 1, value});
        return log_.back();
    }

    std::vector<Message> replay(std::uint64_t first, std::uint64_t last) const {
        last = std::min<std::uint64_t>(last, log_.size());
        if (first > last) return {};
        return {log_.begin() + static_cast<std::ptrdiff_t>(first - 1), log_.begin() + static_cast<std::ptrdiff_t>(last)};
    }

private:
    std::vector<Message> log_;  // log_[i] has sequence number i + 1
};

class Replica {
public:
    std::optional<Gap> receive(const Message& m) {
        if (m.seq > applied_) early_.emplace(m.seq, m.value);  // does nothing if it's already held
        if (auto it = early_.begin(); it != early_.end() && it->first == applied_ + 1) {
            state_ = state_ * 31 + static_cast<std::uint64_t>(it->second);
            ++applied_;
            early_.erase(it);
        }
        if (early_.empty()) return std::nullopt;
        return Gap{applied_ + 1, early_.begin()->first - 1};
    }

    std::uint64_t applied() const { return applied_; }
    std::uint64_t state() const { return state_; }

private:
    std::map<std::uint64_t, std::int64_t> early_;  // always after a gap
    std::uint64_t applied_ = 0;                    // also the last sequence number applied
    std::uint64_t state_ = 0;
};
