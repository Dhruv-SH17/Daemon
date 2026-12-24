#pragma once
#include <cstdint>
#include <unordered_map>

struct Limits { std::int64_t max_quantity, max_notional, max_position; };
enum class Side { Buy, Sell };
struct Order { std::uint64_t id; Side side; std::int64_t price; std::int64_t quantity; };
enum class Verdict { Accepted, Halted, Invalid, TooLarge, TooMuchNotional, PositionLimit };

class RiskGate {
public:
    explicit RiskGate(Limits limits) : limits_(limits) {}

    Verdict check(const Order& o) {
        if (halted_) return Verdict::Halted;
        if (o.price <= 0 || o.quantity <= 0 || open_.contains(o.id)) return Verdict::Invalid;
        if (o.quantity > limits_.max_quantity) return Verdict::TooLarge;
        if (o.price * o.quantity > limits_.max_notional) return Verdict::TooMuchNotional;
        // The worst case: everything open on this side fills, and nothing on the other side.
        if (o.side == Side::Buy && position_ + open_buys_ - open_sells_ + o.quantity > limits_.max_position) return Verdict::PositionLimit;
        if (o.side == Side::Sell && position_ + open_buys_ - open_sells_ - o.quantity < -limits_.max_position) return Verdict::PositionLimit;

        open_[o.id] = {o.side, o.quantity};
        open_on(o.side) += o.quantity;
        return Verdict::Accepted;
    }

    bool on_fill(std::uint64_t id, std::int64_t quantity) {
        const auto it = open_.find(id);
        if (it == open_.end() || quantity <= 0 || quantity > it->second.left) return false;
        Open& o = it->second;
        position_ += o.side == Side::Buy ? quantity : -quantity;
        open_on(o.side) -= quantity;
        o.left -= quantity;
        if (o.left == 0) open_.erase(it);
        return true;
    }

    bool on_cancel(std::uint64_t id) {
        const auto it = open_.find(id);
        if (it == open_.end()) return false;
        open_on(it->second.side) -= it->second.left;
        open_.erase(it);
        return true;
    }

    void halt() { halted_ = true; }
    std::int64_t position() const { return position_; }

private:
    struct Open { Side side; std::int64_t left; };

    std::int64_t& open_on(Side s) { return s == Side::Buy ? open_buys_ : open_sells_; }

    Limits limits_;
    std::unordered_map<std::uint64_t, Open> open_;
    std::int64_t position_ = 0;
    std::int64_t open_buys_ = 0;
    std::int64_t open_sells_ = 0;
    bool halted_ = false;
};
