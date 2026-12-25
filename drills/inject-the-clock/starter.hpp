#pragma once
#include <chrono>
#include <functional>

class StaleQuoteGuard {
public:
    using Time = std::chrono::steady_clock::time_point;

    explicit StaleQuoteGuard(std::chrono::milliseconds max_age,
                             std::function<Time()> now = &std::chrono::steady_clock::now)
        : max_age_(max_age) {
        (void)now;  // TODO
    }

    void on_quote() { last_ = std::chrono::steady_clock::now(); }
    bool fresh() const { return std::chrono::steady_clock::now() - last_ <= max_age_; }

private:
    std::chrono::milliseconds max_age_;
    Time last_{};
};
