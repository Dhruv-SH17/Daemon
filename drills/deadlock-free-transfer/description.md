## Task

Move money between two accounts, each with its own mutex.

```cpp
struct Account {
    const int id;             // unique
    std::int64_t balance;     // guarded by mutex
    mutable std::mutex mutex;
};

bool transfer(Account& from, Account& to, std::int64_t amount);
std::int64_t combined(const Account& a, const Account& b);
```

## Requirements

- `transfer` moves `amount` and returns `true`. If `from` doesn't hold enough, it returns `false` and changes nothing.
- `from` and `to` may be the same account. Then nothing changes, and the result says whether the balance covers the amount.
- `combined` returns the sum of both balances **at one moment**. It never sees money in flight. `a` and `b` are different accounts.
- Any number of threads may call both functions, with any accounts in any order. They never deadlock.
- Transfers between unrelated accounts can run at the same time, so don't add a global lock.
- Choose the lock order yourself. `std::lock`, `std::scoped_lock` and `try_lock` aren't allowed here.

`amount` is at least 1.

## Example

```cpp
Account a(1, 100), b(2, 0);
transfer(a, b, 30);   // true:  70 and 30
transfer(a, b, 80);   // false: still 70 and 30
combined(a, b);       // 100
```
