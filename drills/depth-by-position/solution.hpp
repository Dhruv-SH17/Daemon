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
        Half& h = halves_[u.side == Side::buy ? 0 : 1];
        const auto better = [&](std::int64_t a, std::int64_t b) { return u.side == Side::buy ? a > b : a < b; };
        Level* const at = h.levels.data() + (u.position < Depth ? u.position : 0);
        Level* const end = h.levels.data() + h.count;

        switch (u.action) {
            case Action::insert:
                if (u.position > h.count || u.position >= Depth) return false;
                if (u.position > 0 && !better(at[-1].price, u.level.price)) return false;
                if (at != end && !better(u.level.price, at->price)) return false;
                if (h.count == Depth) {
                    std::copy_backward(at, end - 1, end);  // the last level drops off
                } else {
                    std::copy_backward(at, end, end + 1);
                    ++h.count;
                }
                *at = u.level;
                return true;
            case Action::change:
                if (u.position >= h.count || at->price != u.level.price) return false;
                at->qty = u.level.qty;
                return true;
            case Action::remove:
                if (u.position >= h.count) return false;
                std::copy(at + 1, end, at);
                --h.count;
                return true;
        }
        return false;
    }

    std::span<const Level> side(Side s) const {
        const Half& h = halves_[s == Side::buy ? 0 : 1];
        return {h.levels.data(), h.count};
    }

private:
    static_assert(Depth > 0);
    struct Half {
        std::array<Level, Depth> levels{};
        std::size_t count = 0;
    };
    std::array<Half, 2> halves_{};
};
