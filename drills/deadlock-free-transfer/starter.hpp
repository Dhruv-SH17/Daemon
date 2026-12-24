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
    (void)from, (void)to, (void)amount;  // TODO
    return false;
}

inline std::int64_t combined(const Account& a, const Account& b) {
    (void)a, (void)b;  // TODO
    return 0;
}
