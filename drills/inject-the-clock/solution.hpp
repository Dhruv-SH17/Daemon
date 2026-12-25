#pragma once
#include <chrono>
#include <functional>
#include <optional>
#include <utility>

class StaleQuoteGuard {
public:
    using Time = std::chrono::steady_clock::time_point;

    explicit StaleQuoteGuard(std::chrono::milliseconds max_age,
                             std::function<Time()> now = &std::chrono::steady_clock::now)
        : max_age_(max_age), now_(std::move(now)) {}

    void on_quote() { last_ = now_(); }
    bool fresh() const { return last_ && now_() - *last_ <= max_age_; }

private:
    std::chrono::milliseconds max_age_;
    std::function<Time()> now_;
    std::optional<Time> last_;
};
