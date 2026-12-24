#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

class PnlLog {
public:
    void record(std::int64_t pnl) { low_ = marks_.empty() ? pnl : std::min(pnl, low_);
        marks_.push_back({pnl, low_}); }

    bool undo() {
        if (marks_.empty()) return false;
        marks_.pop_back();
        return true;
    }

    std::optional<std::int64_t> latest() const {
        if (marks_.empty()) return std::nullopt;
        return marks_.back().value;
    }

    std::optional<std::int64_t> lowest() const {
        if (marks_.empty()) return std::nullopt;
        return low_;  // BUG: undo never restores it
    }

private:
    struct Mark { std::int64_t value, lowest; };  // lowest: over this mark and all those below it
    std::vector<Mark> marks_;
    std::int64_t low_ = 0;
};
