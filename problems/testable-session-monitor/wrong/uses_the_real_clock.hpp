#pragma once
#include <algorithm>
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
    SessionMonitor(const Clock& clock, Link& link, Time interval)
        : clock_(clock), link_(link), interval_(interval), patience_(interval + interval / 5),
          last_sent_(clock.now()), last_received_(last_sent_) {}

    void on_sent() {
        if (connected_) last_sent_ = clock_.now();
    }

    void on_received() {
        if (!connected_) return;
        last_received_ = clock_.now();
        test_request_.reset();
    }

    void poll() {
        if (!connected_) return;
        const Time now = std::chrono::duration_cast<Time>(std::chrono::steady_clock::now().time_since_epoch());
        if (now >= silence_due()) {
            if (test_request_) {
                connected_ = false;
                link_.disconnect();
            } else {
                test_request_ = last_sent_ = now;
                link_.send_test_request();
            }
        } else if (now >= heartbeat_due()) {
            last_sent_ = now;
            link_.send_heartbeat();
        }
    }

    bool connected() const { return connected_; }

    std::optional<Time> next_deadline() const {
        if (!connected_) return std::nullopt;
        return std::min(silence_due(), heartbeat_due());
    }

private:
    Time heartbeat_due() const { return last_sent_ + interval_; }
    // When to act on the other side's silence: with a test request first, then by disconnecting.
    Time silence_due() const { return test_request_.value_or(last_received_) + patience_; }

    const Clock& clock_;
    Link& link_;
    const Time interval_, patience_;
    Time last_sent_, last_received_;
    std::optional<Time> test_request_;  // when the unanswered one was sent
    bool connected_ = true;
};
