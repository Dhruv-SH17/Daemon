#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

enum class When { AtOrAbove, AtOrBelow };

class PriceAlerts {
public:
    bool add(std::uint64_t id, When when, std::int64_t price) {
        const std::lock_guard lock(mutex_);
        const auto [entry, fresh] = by_id_.try_emplace(id);
        if (!fresh) return false;
        Levels& levels = when == When::AtOrAbove ? above_ : below_;
        entry->second = {when, levels.emplace(price, Alert{next_++, id})};
        return true;
    }

    bool cancel(std::uint64_t id) {
        const std::lock_guard lock(mutex_);
        const auto entry = by_id_.find(id);
        if (entry == by_id_.end()) return false;
        const auto [when, position] = entry->second;
        (when == When::AtOrAbove ? above_ : below_).erase(position);
        by_id_.erase(entry);
        return true;
    }

    void on_price(std::int64_t price, const std::function<void(std::uint64_t id)>& fire) {
        std::vector<Alert> fired;
        {
            const std::lock_guard lock(mutex_);
            for (auto it = above_.begin(); it != above_.upper_bound(price); ++it) fired.push_back(it->second);
            for (auto it = below_.lower_bound(price); it != below_.end(); ++it) fired.push_back(it->second);
        }
        for (const Alert& a : fired) cancel(a.id);
        // The lock is released before calling out: `fire` may use this object, or wait for a thread that does.
        std::ranges::sort(fired, {}, &Alert::sequence);
        for (const Alert& a : fired) fire(a.id);
    }

    std::size_t size() const {
        const std::lock_guard lock(mutex_);
        return by_id_.size();
    }

private:
    struct Alert {
        std::uint64_t sequence;  // the order it was added in
        std::uint64_t id;
    };
    using Levels = std::multimap<std::int64_t, Alert>;

    mutable std::mutex mutex_;  // guards everything below
    Levels above_;  // the ones that fire are at the start
    Levels below_;  // the ones that fire are at the end
    std::unordered_map<std::uint64_t, std::pair<When, Levels::iterator>> by_id_;
    std::uint64_t next_ = 0;
};
