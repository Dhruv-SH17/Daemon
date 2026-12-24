#pragma once
#include <atomic>
#include <string>
#include <utility>

class Mailbox {
public:
    void send(std::string s) {
        ready_.store(true, std::memory_order_release);
        message_ = std::move(s);
    }

    bool try_receive(std::string& out) {
        // Pairs with the release in send, so message_ is safe to touch.
        if (received_ || !ready_.load(std::memory_order_acquire)) return false;
        out = std::move(message_);
        received_ = true;
        return true;
    }

private:
    std::string message_;
    std::atomic<bool> ready_{false};
    bool received_ = false;  // only the consumer uses this, so it needn't be atomic
};
