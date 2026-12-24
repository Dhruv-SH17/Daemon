## Task

A client sends "withdraw 50", and the connection drops before the reply. Did it happen? The client can only send it again. Write an account service where that's safe.

```cpp
enum class Status { Ok, Insufficient, Mismatch, Expired };
struct Request  { std::uint32_t client; std::uint64_t id; std::int64_t amount; };
struct Response { Status status; std::int64_t balance; };

class AccountService {
public:
    AccountService(std::int64_t opening_balance, std::size_t remembered_per_client);
    Response withdraw(const Request& r);
    std::int64_t balance() const;
};
```

All clients withdraw from the same account. Each client numbers its own requests with rising ids, and a retry repeats the id. Messages can be delayed, so requests from one client can arrive out of order.

## Requirements

For each request, in this order:

1. If the client's request with this id is remembered and has the same amount, return the **original response** and change nothing. If the amount is different, return `Mismatch` with the current balance.
2. If the id is less than or equal to the highest id forgotten for this client, return `Expired` with the current balance. The service can't tell whether it's new.
3. Otherwise it's new. If `amount` is more than the balance, the status is `Insufficient`. If not, take it from the balance and return `Ok`. Either way, `balance` is the balance afterwards, and the response is remembered.

After remembering a response, if the client has more than `remembered_per_client` of them, forget the one with the lowest id. `Mismatch` and `Expired` aren't remembered. `amount` is above 0, and `remembered_per_client` is at least 1.

## Example

```cpp
AccountService s(100, 10);
s.withdraw({1, 1, 60});   // Ok, 40
s.withdraw({1, 2, 60});   // Insufficient, 40
s.withdraw({1, 1, 60});   // Ok, 40: a retry, so nothing changes
s.withdraw({2, 1, 30});   // Ok, 10: another client
```
