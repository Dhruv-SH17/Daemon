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

class Connection {
public:
    explicit Connection(Gateway& gateway) : gateway_(gateway), id_(gateway.connect()) {}
    ~Connection() { gateway_.disconnect(id_); }
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;
    int id() const { return id_; }

private:
    Gateway& gateway_;
    int id_;
};

class Session {
public:
    explicit Session(Gateway& gateway) try : orders_(gateway), quotes_(gateway) {
    } catch (...) {
        gateway.disconnect(1);  // the finished member has already closed itself
    }
    int order_id() const { return orders_.id(); }
    int quote_id() const { return quotes_.id(); }

private:
    Connection orders_;  // declared first, so opened first and closed last
    Connection quotes_;
};
