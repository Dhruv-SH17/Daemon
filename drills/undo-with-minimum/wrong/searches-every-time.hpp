#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

class PnlLog {
public:
    void record(std::int64_t pnl) { marks_.push_back({pnl, marks_.empty() ? pnl : std::min(pnl, marks_.back().lowest)}); }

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
        std::int64_t low = marks_[0].value;
        for (const Mark& m : marks_) low = std::min(low, m.value);
        return low;
    }

private:
    struct Mark { std::int64_t value, lowest; };  // lowest: over this mark and all those below it
    std::vector<Mark> marks_;
};
