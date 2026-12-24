#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

enum class Side { buy, sell };
enum class Action { insert, change, remove };
struct Level { std::int64_t price; std::uint32_t qty; };
struct Update { Action action; Side side; std::size_t position; Level level; };

template <std::size_t Depth>
class DepthBook {
public:
    bool apply(const Update& u) {
        (void)u;  // TODO
        return false;
    }

    std::span<const Level> side(Side s) const {
        (void)s;  // TODO
        return {};
    }
};
