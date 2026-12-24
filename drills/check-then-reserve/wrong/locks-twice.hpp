#pragma once
#include <mutex>
#include <string>
#include <unordered_map>

class Inventory {
public:
    void add(const std::string& symbol, int qty) {
        std::lock_guard lock(mutex_);
        shares_[symbol] += qty;
    }

    int available(const std::string& symbol) const {
        std::lock_guard lock(mutex_);
        const auto it = shares_.find(symbol);
        return it == shares_.end() ? 0 : it->second;
    }

    bool reserve(const std::string& symbol, int qty) {
        std::lock_guard lock(mutex_);
        if (available(symbol) < qty) return false;
        shares_[symbol] -= qty;
        return true;
    }

    bool move(const std::string& from, const std::string& to, int qty) {
        std::lock_guard lock(mutex_);
        if (!take_locked(from, qty)) return false;
        shares_[to] += qty;
        return true;
    }

    int total() const {
        std::lock_guard lock(mutex_);
        int sum = 0;
        for (const auto& [symbol, qty] : shares_) sum += qty;
        return sum;
    }

private:
    // The caller must hold mutex_. The check and the update are one step to everyone else.
    bool take_locked(const std::string& symbol, int qty) {
        const auto it = shares_.find(symbol);
        if (it == shares_.end() || it->second < qty) return false;
        it->second -= qty;
        return true;
    }

    mutable std::mutex mutex_;
    std::unordered_map<std::string, int> shares_;
};
