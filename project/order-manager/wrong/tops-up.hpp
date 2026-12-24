// Wrong: replaces an order whenever its open quantity differs from the target, so every part fill loses its place in the queue.
#pragma once
#include "types.hpp"
#include <optional>
#include <vector>

struct Limits {
    Qty max_order = 20;               // lots in one order
    std::int64_t max_notional = 1'000'000;  // price times quantity of one order, ignoring the sign of the price
    std::int64_t max_position = 50;   // in lots, long or short, for each instrument
    std::size_t max_per_second = 1000;  // new orders in any one second
};

template <class Gateway>
class OrderManager {
public:
    OrderManager(Gateway& gateway, std::size_t instruments, Limits limits)
        : gateway_(gateway), limits_(limits), slots_(instruments * 2), position_(instruments), sent_(limits.max_per_second) {}

    void set_target(Instrument i, Side side, Quote target, std::uint64_t now) {
        Slot& s = slots_[index(i, side)];
        s.target = target;
        work(s, i, side, now);
    }

    std::optional<Fill> on(const Filled& m, std::uint64_t) {
        Slot* s = find(m.id);
        if (!s || m.qty <= 0 || m.qty > s->open) {  // our picture of the world is wrong
            halt();
            return std::nullopt;
        }
        const std::size_t at = static_cast<std::size_t>(s - slots_.data());
        const Fill fill{static_cast<Instrument>(at / 2), at % 2 == 0 ? Side::buy : Side::sell, m.price, m.qty};
        position_[fill.instrument] += fill.side == Side::buy ? m.qty : -std::int64_t{m.qty};
        if ((s->open -= m.qty) == 0) *s = {};  // the target was used up too: wait for a new one
        return fill;
    }
    void on(const Rejected& m, std::uint64_t) {
        if (Slot* s = find(m.id)) *s = {};  // sending the same order again would only be rejected again
    }
    void on(const Cancelled& m, std::uint64_t now) {
        Slot* s = find(m.id);
        if (!s) return;
        s->id = 0, s->open = 0, s->cancelling = false;
        const std::size_t at = static_cast<std::size_t>(s - slots_.data());
        work(*s, static_cast<Instrument>(at / 2), at % 2 == 0 ? Side::buy : Side::sell, now);
    }

    void halt() {
        halted_ = true;
        for (Slot& s : slots_) cancel(s);
    }

    bool halted() const { return halted_; }
    std::int64_t position(Instrument i) const { return position_[i]; }
    std::uint64_t blocked() const { return blocked_; }

private:
    // At most one order for each instrument and side.
    struct Slot {
        std::uint64_t id = 0;  // 0 when there's no order
        Price price = 0;
        Qty open = 0;
        bool cancelling = false;
        Quote target;
    };

    static std::size_t index(Instrument i, Side side) { return std::size_t{i} * 2 + (side == Side::sell); }

    // An id is made of a counter and the slot's index, so finding the slot takes no search.
    Slot* find(std::uint64_t id) {
        Slot& s = slots_[id % slots_.size()];
        return id != 0 && s.id == id ? &s : nullptr;
    }

    void cancel(Slot& s) {
        if (s.id == 0 || s.cancelling) return;
        s.cancelling = true;
        gateway_.send(CancelOrder{s.id});
    }

    // Moves one slot towards its target. A replacement waits until the old order has certainly gone.
    void work(Slot& s, Instrument i, Side side, std::uint64_t now) {
        if (s.id != 0) {
            if (s.target.qty != s.open || s.target.price != s.price) cancel(s);
            return;
        }
        if (s.target.qty <= 0) return;
        if (!allowed(i, side, s.target, now)) return void(++blocked_);
        sent_[next_sent_] = now + 1;
        next_sent_ = (next_sent_ + 1) % sent_.size();
        s.id = ++counter_ * slots_.size() + index(i, side);
        s.price = s.target.price, s.open = s.target.qty;
        gateway_.send(NewOrder{s.id, i, side, s.price, s.open});
    }

    bool allowed(Instrument i, Side side, const Quote& q, std::uint64_t now) const {
        if (halted_ || q.qty > limits_.max_order) return false;
        const std::int64_t highest = limits_.max_notional / q.qty;  // divided, so it can't overflow
        if (q.price > highest || q.price < -highest) return false;
        const std::int64_t after = side == Side::buy ? position_[i] + q.qty : -(position_[i] - q.qty);
        if (after > limits_.max_position) return false;
        if (sent_.empty()) return false;
        const std::uint64_t oldest = sent_[next_sent_];  // a time plus 1, or 0 if never used
        return oldest == 0 || now - (oldest - 1) >= 1'000'000'000;
    }

    Gateway& gateway_;
    Limits limits_;
    std::vector<Slot> slots_;
    std::vector<std::int64_t> position_;
    std::vector<std::uint64_t> sent_;  // a ring with the times of the latest new orders
    std::size_t next_sent_ = 0;
    std::uint64_t counter_ = 0, blocked_ = 0;
    bool halted_ = false;
};
