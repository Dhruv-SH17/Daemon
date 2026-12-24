#pragma once
#include <cstdint>
#include <optional>
#include <vector>

class PnlLog {
public:
    void record(std::int64_t pnl) {
        marks_.push_back(pnl);
        if (lows_.empty() || pnl < lows_.back()) lows_.push_back(pnl);  // BUG: should be <=
    }
    bool undo() {
        if (marks_.empty()) return false;
        if (!lows_.empty() && marks_.back() == lows_.back()) lows_.pop_back();
        marks_.pop_back();
        return true;
    }
    std::optional<std::int64_t> latest() const { return marks_.empty() ? std::nullopt : std::optional(marks_.back()); }
    std::optional<std::int64_t> lowest() const { return lows_.empty() ? std::nullopt : std::optional(lows_.back()); }

private:
    std::vector<std::int64_t> marks_, lows_;
};
