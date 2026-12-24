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
    (void)fills; (void)mids; (void)horizon_ns;  // TODO
    return std::nullopt;
}
