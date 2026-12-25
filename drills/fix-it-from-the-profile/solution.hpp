#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

struct Fill {
    std::uint32_t symbol;
    std::int64_t qty;    // above 0 for a buy, below 0 for a sell
    std::int64_t price;  // in ticks
};

// Keeps debug lines while it's switched on. It can be switched at any time.
class DebugLog {
public:
    void enable(bool on) { on_ = on; }
    bool enabled() const { return on_; }
    void write(std::string line) {
        if (on_) lines_.push_back(std::move(line));
    }
    const std::vector<std::string>& lines() const { return lines_; }

private:
    bool on_ = false;
    std::vector<std::string> lines_;
};

class PositionLimits {
public:
    PositionLimits(std::vector<std::int64_t> limits, DebugLog& log) : limits_(std::move(limits)), log_(log) {}

    // Adds the fill, and says whether the position is still within the symbol's limit.
    bool on_fill(const Fill& f) {
        const std::int64_t position = positions_[f.symbol] += f.qty;
        if (log_.enabled()) log_.write(describe(f, position));
        return within_limit(f.symbol, position);
    }

    std::int64_t position(std::uint32_t symbol) const {
        const auto it = positions_.find(symbol);
        return it == positions_.end() ? 0 : it->second;
    }

    const std::vector<std::int64_t>& limits() const { return limits_; }

private:
    static std::string describe(const Fill& f, std::int64_t position) {
        char text[128];
        const int n = std::snprintf(text, sizeof text, "symbol=%u qty=%lld price=%lld position=%lld", f.symbol,
                                    static_cast<long long>(f.qty), static_cast<long long>(f.price), static_cast<long long>(position));
        return std::string(text, static_cast<std::size_t>(n));
    }

    bool within_limit(std::uint32_t symbol, std::int64_t position) const {
        const auto& all = limits();
        return position <= all[symbol] && -position <= all[symbol];
    }

    std::map<std::uint32_t, std::int64_t> positions_;  // TODO: trees are slow, use something faster
    std::vector<std::int64_t> limits_;
    DebugLog& log_;
};
