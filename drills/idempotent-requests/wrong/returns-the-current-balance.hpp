#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <unordered_map>

enum class Status { Ok, Insufficient, Mismatch, Expired };
struct Request { std::uint32_t client; std::uint64_t id; std::int64_t amount; };
struct Response { Status status; std::int64_t balance; };

class AccountService {
public:
    AccountService(std::int64_t opening_balance, std::size_t remembered_per_client)
        : balance_(opening_balance), limit_(remembered_per_client) {}

    Response withdraw(const Request& r) {
        Client& c = clients_[r.client];
        if (auto it = c.done.find(r.id); it != c.done.end()) {
            if (it->second.amount == r.amount) return {it->second.response.status, balance_};
            return {Status::Mismatch, balance_};
        }
        if (c.any_forgotten && r.id <= c.highest_forgotten) return {Status::Expired, balance_};

        Status status = Status::Insufficient;
        if (r.amount <= balance_) {
            balance_ -= r.amount;
            status = Status::Ok;
        }
        const Response response{status, balance_};
        c.done[r.id] = {r.amount, response};  // refusals are remembered too
        if (c.done.size() > limit_) {
            c.highest_forgotten = c.done.begin()->first;
            c.any_forgotten = true;
            c.done.erase(c.done.begin());
        }
        return response;
    }

    std::int64_t balance() const { return balance_; }

private:
    struct Done { std::int64_t amount; Response response; };
    struct Client {
        std::map<std::uint64_t, Done> done;  // lowest id first, which is the next to forget
        std::uint64_t highest_forgotten = 0;
        bool any_forgotten = false;
    };

    std::int64_t balance_;
    std::size_t limit_;
    std::unordered_map<std::uint32_t, Client> clients_;
};
