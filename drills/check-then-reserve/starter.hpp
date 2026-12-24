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

    // TODO: two threads can both pass the check
    bool reserve(const std::string& symbol, int qty) {
        if (available(symbol) < qty) return false;
        add(symbol, -qty);
        return true;
    }

    bool move(const std::string& from, const std::string& to, int qty) {
        (void)from, (void)to, (void)qty;  // TODO
        return false;
    }

    int total() const {
        std::lock_guard lock(mutex_);
        int sum = 0;
        for (const auto& [symbol, qty] : shares_) sum += qty;
        return sum;
    }

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, int> shares_;
};
