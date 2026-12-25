#pragma once
#include <chrono>
#include <optional>

using Time = std::chrono::milliseconds;  // since some fixed moment

struct Clock {
    virtual ~Clock() = default;
    virtual Time now() const = 0;
};
struct Link {
    virtual ~Link() = default;
    virtual void send_heartbeat() = 0;
    virtual void send_test_request() = 0;
    virtual void disconnect() = 0;
};

class SessionMonitor {
public:
    SessionMonitor(const Clock& clock, Link& link, Time interval) {
        (void)clock, (void)link, (void)interval;  // TODO
    }
    void on_sent() {}      // TODO
    void on_received() {}  // TODO
    void poll() {}         // TODO
    bool connected() const { return true; }  // TODO
    std::optional<Time> next_deadline() const { return std::nullopt; }  // TODO
};
