#pragma once
#include <cstdint>
#include <mutex>

struct Account {
    Account(int id_, std::int64_t balance_) : id(id_), balance(balance_) {}
    const int id;          // unique
    std::int64_t balance;  // guarded by mutex
    mutable std::mutex mutex;
};

inline bool transfer(Account& from, Account& to, std::int64_t amount) {
    if (&from == &to) {  // locking the same mutex twice would hang
        std::lock_guard lock(from.mutex);
        return from.balance >= amount;
    }
    // Every thread locks the smaller id first, so no cycle of waiting threads can form.
    const bool from_first = from.id < to.id;
    std::lock_guard first(from_first ? from.mutex : to.mutex);
    std::lock_guard second(from_first ? to.mutex : from.mutex);
    if (from.balance < amount) return false;
    from.balance -= amount;
    to.balance += amount;
    return true;
}

inline std::int64_t combined(const Account& a, const Account& b) {
    const bool a_first = a.id < b.id;
    std::lock_guard first(a_first ? a.mutex : b.mutex);
    std::lock_guard second(a_first ? b.mutex : a.mutex);
    return a.balance + b.balance;
}
