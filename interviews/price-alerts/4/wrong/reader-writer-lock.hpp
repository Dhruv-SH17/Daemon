#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <shared_mutex>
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
        {
            const std::shared_lock lock(mutex_);
            if ((above_.empty() || price < above_.begin()->first) && (below_.empty() || price > below_.rbegin()->first)) return;
        }
        std::vector<Alert> fired;
        {
            const std::lock_guard lock(mutex_);
            take(above_, above_.begin(), above_.upper_bound(price), fired);
            take(below_, below_.lower_bound(price), below_.end(), fired);
        }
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

    // Call with the lock held.
    void take(Levels& levels, Levels::iterator first, Levels::iterator last, std::vector<Alert>& fired) {
        for (auto it = first; it != last; ++it) {
            fired.push_back(it->second);
            by_id_.erase(it->second.id);
        }
        levels.erase(first, last);
    }

    mutable std::shared_mutex mutex_;  // guards everything below
    Levels above_;  // the ones that fire are at the start
    Levels below_;  // the ones that fire are at the end
    std::unordered_map<std::uint64_t, std::pair<When, Levels::iterator>> by_id_;
    std::uint64_t next_ = 0;
};
