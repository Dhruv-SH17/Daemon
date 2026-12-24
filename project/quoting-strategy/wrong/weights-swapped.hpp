// Weights each price by its own quantity, so the fair price moves the wrong way.
#pragma once
#include "types.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

struct QuoteParams {
    double half_spread = 1.5;        // ticks from the centre to each quote
    double skew_per_lot = 0.02;      // ticks to move the centre for each lot held
    Qty size = 10;                   // the usual quantity on each side
    std::int64_t max_position = 50;  // in lots, long or short
    Price tolerance = 1;             // keep an old price that's within this many ticks of the new one
};

class Strategy {
public:
    Strategy(std::size_t instruments, QuoteParams params) : params_(params), state_(instruments) {}

    Quotes quote(Instrument i, const Bbo& best, bool valid) {
        State& s = state_[i];
        if (!valid || best.bid_qty == 0 || best.ask_qty == 0 || best.bid >= best.ask) return s.last = {};

        const auto bid_qty = static_cast<double>(best.bid_qty), ask_qty = static_cast<double>(best.ask_qty);
        const double fair = (static_cast<double>(best.bid) * bid_qty + static_cast<double>(best.ask) * ask_qty) / (bid_qty + ask_qty);
        const double centre = fair - params_.skew_per_lot * static_cast<double>(s.position);

        Quotes q;
        q.bid.price = settle(static_cast<Price>(std::floor(centre - params_.half_spread)), s.last.bid);
        q.ask.price = settle(static_cast<Price>(std::ceil(centre + params_.half_spread)), s.last.ask);
        q.bid.price = std::min(q.bid.price, best.ask - 1);
        q.ask.price = std::max(q.ask.price, best.bid + 1);
        q.bid.qty = room(params_.max_position - s.position);
        q.ask.qty = room(params_.max_position + s.position);
        if (q.bid.qty == 0) q.bid = {};
        if (q.ask.qty == 0) q.ask = {};
        return s.last = q;
    }

    void on_fill(Instrument i, Side side, Price price, Qty qty) {
        const std::int64_t signed_qty = side == Side::buy ? qty : -std::int64_t{qty};
        state_[i].position += signed_qty;
        state_[i].cash -= signed_qty * price;
    }

    std::int64_t position(Instrument i) const { return state_[i].position; }
    double pnl(Instrument i, double mark) const {
        return static_cast<double>(state_[i].cash) + static_cast<double>(state_[i].position) * mark;
    }

private:
    struct State {
        std::int64_t position = 0, cash = 0;
        Quotes last;
    };

    // Moving an order loses its place in the queue, so a small change isn't worth it.
    Price settle(Price target, const Quote& last) const {
        return last.qty > 0 && std::abs(target - last.price) <= params_.tolerance ? last.price : target;
    }
    Qty room(std::int64_t left) const { return static_cast<Qty>(std::clamp<std::int64_t>(left, 0, params_.size)); }

    QuoteParams params_;
    std::vector<State> state_;
};
