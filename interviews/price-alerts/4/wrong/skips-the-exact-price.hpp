#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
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
        update_nearest();
        return true;
    }

    bool cancel(std::uint64_t id) {
        const std::lock_guard lock(mutex_);
        const auto entry = by_id_.find(id);
        if (entry == by_id_.end()) return false;
        const auto [when, position] = entry->second;
        (when == When::AtOrAbove ? above_ : below_).erase(position);
        by_id_.erase(entry);
        update_nearest();
        return true;
    }

    void on_price(std::int64_t price, const std::function<void(std::uint64_t id)>& fire) {
        // Nearly every trade ends here. Acquire pairs with the release in update_nearest.
        if (price <= nearest_.above.load(std::memory_order_acquire) && price >= nearest_.below.load(std::memory_order_acquire)) return;
        std::vector<Alert> fired;
        {
            const std::lock_guard lock(mutex_);
            take(above_, above_.begin(), above_.upper_bound(price), fired);
            take(below_, below_.lower_bound(price), below_.end(), fired);
            update_nearest();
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

    // Call with the lock held, after every change. With no alerts, only the most extreme price takes the slow path.
    void update_nearest() {
        const std::int64_t above = above_.empty() ? std::numeric_limits<std::int64_t>::max() : above_.begin()->first;
        const std::int64_t below = below_.empty() ? std::numeric_limits<std::int64_t>::min() : below_.rbegin()->first;
        // Storing the same value again would still take the cache line from every trade thread.
        if (nearest_.above.load(std::memory_order_relaxed) != above) nearest_.above.store(above, std::memory_order_release);
        if (nearest_.below.load(std::memory_order_relaxed) != below) nearest_.below.store(below, std::memory_order_release);
    }

    // Call with the lock held.
    void take(Levels& levels, Levels::iterator first, Levels::iterator last, std::vector<Alert>& fired) {
        for (auto it = first; it != last; ++it) {
            fired.push_back(it->second);
            by_id_.erase(it->second.id);
        }
        levels.erase(first, last);
    }

    // Read by every trade, so it has a cache line to itself, away from the mutex.
    struct alignas(64) Nearest {
        std::atomic<std::int64_t> above{std::numeric_limits<std::int64_t>::max()};
        std::atomic<std::int64_t> below{std::numeric_limits<std::int64_t>::min()};
    };
    Nearest nearest_;  // written with the lock held

    mutable std::mutex mutex_;  // guards everything below
    Levels above_;  // the ones that fire are at the start
    Levels below_;  // the ones that fire are at the end
    std::unordered_map<std::uint64_t, std::pair<When, Levels::iterator>> by_id_;
    std::uint64_t next_ = 0;
};
