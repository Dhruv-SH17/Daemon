#pragma once
#include <cstddef>
#include <cstdint>

enum class Status { Ok, Insufficient, Mismatch, Expired };
struct Request { std::uint32_t client; std::uint64_t id; std::int64_t amount; };
struct Response { Status status; std::int64_t balance; };

class AccountService {
public:
    AccountService(std::int64_t opening_balance, std::size_t remembered_per_client) : balance_(opening_balance) {
        (void)remembered_per_client;  // TODO
    }

    // Applies every copy of a request. TODO: make retries safe.
    Response withdraw(const Request& r) {
        if (r.amount > balance_) return {Status::Insufficient, balance_};
        balance_ -= r.amount;
        return {Status::Ok, balance_};
    }

    std::int64_t balance() const { return balance_; }

private:
    std::int64_t balance_;
};
