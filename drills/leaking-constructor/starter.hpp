#pragma once
#include <stdexcept>
#include <vector>

// Given: don't change this.
struct Gateway {
    int open = 0;             // connections open now
    int connects_left = -1;   // connects allowed before a refusal, or -1 for no limit
    int last_id = 0;
    std::vector<int> closed;  // ids, in the order they were closed

    int connect() {
        if (connects_left == 0) throw std::runtime_error("refused");
        if (connects_left > 0) --connects_left;
        ++open;
        return ++last_id;
    }
    void disconnect(int id) {
        --open;
        closed.push_back(id);
    }
};

// TODO: this leaks if the second connect throws.
class Session {
public:
    explicit Session(Gateway& gateway) : gateway_(gateway) {
        order_id_ = gateway_.connect();
        quote_id_ = gateway_.connect();
    }
    ~Session() {
        gateway_.disconnect(quote_id_);
        gateway_.disconnect(order_id_);
    }
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    int order_id() const { return order_id_; }
    int quote_id() const { return quote_id_; }

private:
    Gateway& gateway_;
    int order_id_ = 0;
    int quote_id_ = 0;
};
