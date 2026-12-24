// The last check before an order leaves the building.
// Strategy threads reserve room under an account's limit before they send an order, and give it back when the
// order is filled or cancelled. Any number of threads can use one gate at the same time.
#pragma once
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

enum class Decision : std::uint8_t { accepted, invalid, unknown_account, duplicate, over_limit, halted };

inline std::string_view name_of(Decision d) {
    switch (d) {
        case Decision::accepted: return "accepted";
        case Decision::invalid: return "invalid";
        case Decision::unknown_account: return "unknown account";
        case Decision::duplicate: return "duplicate";
        case Decision::over_limit: return "over limit";
        case Decision::halted: return "halted";
    }
    return "?";
}

struct GateStats {
    std::uint64_t accepted = 0;
    std::uint64_t rejected = 0;
    std::uint64_t closed = 0;          // orders that were released, or reduced to nothing
    std::int64_t accepted_amount = 0;  // the total of every accepted order

    bool operator==(const GateStats&) const = default;
};

struct AccountView {
    std::string name;
    std::int64_t limit = 0;
    std::int64_t used = 0;
    std::size_t orders = 0;
};

// Keeps the latest decisions for the support desk. Safe to use from any thread.
class Journal {
public:
    explicit Journal(std::size_t capacity) : capacity_(capacity) {}

    void write(std::string_view account, std::uint64_t order, std::int64_t amount, Decision decision) {
        std::string line(account);
        line += " #";
        line += std::to_string(order);
        line += ' ';
        line += std::to_string(amount);
        line += ' ';
        line += name_of(decision);
        std::lock_guard lock(mutex_);
        if (lines_.size() == capacity_) lines_.pop_front();
        lines_.push_back(std::move(line));
        ++written_;
    }

    std::vector<std::string> latest() const {
        std::lock_guard lock(mutex_);
        return {lines_.begin(), lines_.end()};
    }

    std::uint64_t written() const {
        std::lock_guard lock(mutex_);
        return written_;
    }

private:
    const std::size_t capacity_;
    mutable std::mutex mutex_;
    std::deque<std::string> lines_;
    std::uint64_t written_ = 0;
};

class RiskGate {
public:
    static constexpr std::size_t kJournalLines = 1000;

    RiskGate() : journal_(kJournalLines) {}
    RiskGate(const RiskGate&) = delete;
    RiskGate& operator=(const RiskGate&) = delete;

    // ---------- Setting up ----------

    // Accounts can be added while orders are flowing. They're never removed.
    // Returns false if the name is taken, or the limit is negative.
    bool add_account(const std::string& name, std::int64_t limit) {
        if (name.empty() || limit < 0) return false;
        std::unique_lock lock(accounts_mutex_);
        return accounts_.try_emplace(name, std::make_unique<Account>(limit)).second;
    }

    // A lower limit doesn't affect orders that are already open.
    bool set_limit(const std::string& name, std::int64_t limit) {
        Account* a = find(name);
        if (!a || limit < 0) return false;
        std::lock_guard lock(a->mutex);
        a->limit = limit;
        return true;
    }

    // ---------- Orders ----------

    // Reserves `amount` for a new order. Only send the order if this returns `accepted`.
    Decision try_reserve(const std::string& name, std::uint64_t order, std::int64_t amount) {
        if (halted_.load()) return reject(name, order, amount, Decision::halted);
        if (amount <= 0) return reject(name, order, amount, Decision::invalid);
        Account* a = find(name);
        if (!a) return reject(name, order, amount, Decision::unknown_account);

        const Decision decision = reserve(*a, order, amount);
        if (decision != Decision::accepted) return reject(name, order, amount, decision);

        // Writing the journal formats a string, so don't hold the account up while that's done.
        journal_.write(name, order, amount, decision);

        std::lock_guard lock(stats_mutex_);
        ++stats_.accepted;
        stats_.accepted_amount += amount;
        return Decision::accepted;
    }

    // Changes how much an open order needs, after it was replaced on the exchange. A halt doesn't prevent this.
    // Returns false, and changes nothing, if the order isn't open or the account has no room for the difference.
    bool resize(const std::string& name, std::uint64_t order, std::int64_t amount) {
        Account* a = find(name);
        if (!a || amount <= 0) return false;
        std::lock_guard lock(a->mutex);
        const auto it = a->open.find(order);
        if (it == a->open.end()) return false;
        const std::int64_t more = amount - it->second;
        if (more > 0 && more > a->limit - a->used) return false;
        it->second = amount;
        a->used += more;
        return true;
    }

    // Part of an order was filled or cancelled, so it needs less room.
    // Returns false if the order isn't open, or doesn't have that much left.
    bool reduce(const std::string& name, std::uint64_t order, std::int64_t amount) {
        Account* a = find(name);
        if (!a || amount <= 0) return false;
        std::lock_guard lock(a->mutex);
        const auto it = a->open.find(order);
        if (it == a->open.end() || amount > it->second) return false;
        it->second -= amount;
        a->used -= amount;
        if (it->second == 0) close(*a, it);
        return true;
    }

    // The order has gone, so give back everything that it had left. Returns how much that was.
    std::int64_t release(const std::string& name, std::uint64_t order) {
        Account* a = find(name);
        if (!a) return 0;
        std::lock_guard lock(a->mutex);
        const auto it = a->open.find(order);
        if (it == a->open.end()) return 0;
        const std::int64_t left = it->second;
        a->used -= left;
        close(*a, it);
        return left;
    }

    // ---------- Stopping ----------

    // From now on, no order is accepted. Open orders keep their room until they're released.
    void halt() { halted_.store(true); }
    void resume() { halted_.store(false); }
    bool halted() const { return halted_.load(); }

    // Waits until the account has no open orders. Several threads can wait for the same account.
    // Returns false straight away if there's no such account.
    bool wait_until_flat(const std::string& name) {
        Account* a = find(name);
        if (!a) return false;
        std::unique_lock lock(a->mutex);
        a->flat.wait(lock, [a] { return a->open.empty(); });
        return true;
    }

    // Halts, then waits for every account that exists now.
    void drain() {
        halt();
        for (const std::string& name : names()) wait_until_flat(name);
    }

    // ---------- Queries ----------

    std::int64_t used(const std::string& name) const {
        const Account* a = find(name);
        if (!a) return 0;
        std::lock_guard lock(a->mutex);
        return a->used;
    }

    std::int64_t limit(const std::string& name) const {
        const Account* a = find(name);
        if (!a) return 0;
        std::lock_guard lock(a->mutex);
        return a->limit;
    }

    // How much more could be reserved. It's 0 if the limit was lowered below what's in use.
    std::int64_t headroom(const std::string& name) const {
        const Account* a = find(name);
        if (!a) return 0;
        std::lock_guard lock(a->mutex);
        const std::int64_t room = a->limit - a->used;
        return room > 0 ? room : 0;
    }

    // How much an open order has left, or nothing if it isn't open.
    std::optional<std::int64_t> open_amount(const std::string& name, std::uint64_t order) const {
        const Account* a = find(name);
        if (!a) return std::nullopt;
        std::lock_guard lock(a->mutex);
        const auto it = a->open.find(order);
        if (it == a->open.end()) return std::nullopt;
        return it->second;
    }

    // Each account is read at one moment, but different accounts may be read at slightly different ones.
    std::vector<AccountView> accounts() const {
        std::vector<AccountView> views;
        std::shared_lock directory(accounts_mutex_);
        views.reserve(accounts_.size());
        for (const auto& [name, a] : accounts_) {
            std::lock_guard lock(a->mutex);
            views.push_back({name, a->limit, a->used, a->open.size()});
        }
        return views;
    }

    // Safe to call at any time.
    GateStats stats() const {
        std::lock_guard lock(stats_mutex_);
        return stats_;
    }

    const Journal& journal() const { return journal_; }

private:
    using OpenOrders = std::unordered_map<std::uint64_t, std::int64_t>;  // what each order has left

    // Everything except the mutex and the condition variable is protected by `mutex`.
    struct Account {
        explicit Account(std::int64_t most) : limit(most) {}

        mutable std::mutex mutex;
        std::condition_variable flat;  // the last open order has closed
        std::int64_t limit;
        std::int64_t used = 0;
        OpenOrders open;
    };

    // Accounts are never removed, and each has its own allocation, so the pointer stays good without the lock.
    Account* find(const std::string& name) const {
        std::shared_lock lock(accounts_mutex_);
        const auto it = accounts_.find(name);
        return it == accounts_.end() ? nullptr : it->second.get();
    }

    std::vector<std::string> names() const {
        std::vector<std::string> all;
        std::shared_lock lock(accounts_mutex_);
        for (const auto& [name, a] : accounts_) all.push_back(name);
        return all;
    }

    // Decides whether the account has room for the order, and takes the room if so, all under one lock.
    Decision reserve(Account& a, std::uint64_t order, std::int64_t amount) {
        std::lock_guard lock(a.mutex);
        // Looked at under the lock, so that a thread that halts and then locks the account sees every accepted order.
        if (halted_.load()) return Decision::halted;
        if (a.open.contains(order)) return Decision::duplicate;
        if (amount > a.limit - a.used) return Decision::over_limit;
        a.open.emplace(order, amount);
        a.used += amount;
        return Decision::accepted;
    }

    Decision reject(const std::string& name, std::uint64_t order, std::int64_t amount, Decision why) {
        journal_.write(name, order, amount, why);
        std::lock_guard lock(stats_mutex_);
        ++stats_.rejected;
        return why;
    }

    // Call this with the account locked.
    void close(Account& a, OpenOrders::iterator it) {
        a.open.erase(it);
        {
            std::lock_guard lock(stats_mutex_);
            ++stats_.closed;
        }
        if (a.open.empty()) a.flat.notify_all();
    }

    mutable std::shared_mutex accounts_mutex_;  // protects the map, but not what's in each account
    std::unordered_map<std::string, std::unique_ptr<Account>> accounts_;
    std::atomic<bool> halted_{false};
    mutable std::mutex stats_mutex_;  // taken after an account's mutex, never before
    GateStats stats_;
    Journal journal_;
};
