#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <list>
#include <unordered_map>
#include <utility>
#include <vector>

// BUG: visits every tick, so a long idle gap takes forever.
class TimerWheel {
public:
    using Callback = std::function<void()>;
    using TimerId = std::uint64_t;

    explicit TimerWheel(std::uint64_t start = 0) : now_(start), slots_(256) {}

    TimerId schedule(std::uint64_t delay, Callback cb) {
        const std::uint64_t deadline = now_ + (delay ? delay : 1);
        auto& slot = slots_[deadline % 256];
        slot.push_back({next_id_, deadline, std::move(cb)});
        where_[next_id_] = std::prev(slot.end());
        return next_id_++;
    }
    bool cancel(TimerId id) {
        const auto it = where_.find(id);
        if (it == where_.end()) return false;
        slots_[it->second->deadline % 256].erase(it->second);
        where_.erase(it);
        return true;
    }
    std::size_t advance(std::uint64_t target) {
        std::size_t fired = 0;
        while (now_ < target) {
            auto& slot = slots_[++now_ % 256];
            for (bool found = true; found;) {
                found = false;
                for (auto it = slot.begin(); it != slot.end(); ++it) {
                    if (it->deadline != now_) continue;
                    const Callback cb = std::move(it->cb);
                    where_.erase(it->id);
                    slot.erase(it);
                    cb();
                    ++fired;
                    found = true;
                    break;
                }
            }
        }
        return fired;
    }
    std::uint64_t now() const { return now_; }
    std::size_t size() const { return where_.size(); }

private:
    struct Timer { TimerId id; std::uint64_t deadline; Callback cb; };
    std::uint64_t now_, next_id_ = 0;
    std::vector<std::list<Timer>> slots_;
    std::unordered_map<TimerId, std::list<Timer>::iterator> where_;
};
