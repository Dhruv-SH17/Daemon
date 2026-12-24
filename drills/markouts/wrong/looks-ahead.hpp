#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

enum class Side { buy, sell };
struct Fill { std::int64_t t_ns; Side side; double price; std::uint32_t qty; };
struct Mid { std::int64_t t_ns; double price; };  // the mid price from this time on

inline std::optional<double> average_markout(std::span<const Fill> fills, std::span<const Mid> mids,
                                             std::int64_t horizon_ns) {
    if (mids.empty()) return std::nullopt;
    double total = 0, units = 0;
    std::size_t next = 0;  // the first mid that's later than the current target
    for (const Fill& f : fills) {
        const std::int64_t target = f.t_ns + horizon_ns;
        if (target > mids.back().t_ns) break;  // not known yet, and nor is any later fill
        while (next < mids.size() && mids[next].t_ns <= target) ++next;
        if (next == 0) continue;  // before the first mid
        const double m = mids[next < mids.size() ? next : next - 1].price;
        total += (f.side == Side::buy ? m - f.price : f.price - m) * f.qty;
        units += f.qty;
    }
    if (units == 0) return std::nullopt;
    return total / units;
}
