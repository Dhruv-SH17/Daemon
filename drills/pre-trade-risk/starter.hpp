#pragma once
#include <cstdint>

struct Limits { std::int64_t max_quantity, max_notional, max_position; };
enum class Side { Buy, Sell };
struct Order { std::uint64_t id; Side side; std::int64_t price; std::int64_t quantity; };
enum class Verdict { Accepted, Halted, Invalid, TooLarge, TooMuchNotional, PositionLimit };

class RiskGate {
public:
    explicit RiskGate(Limits limits) {
        (void)limits;  // TODO
    }
    Verdict check(const Order& o) {
        (void)o;  // TODO
        return Verdict::Accepted;
    }
    bool on_fill(std::uint64_t id, std::int64_t quantity) {
        (void)id, (void)quantity;  // TODO
        return false;
    }
    bool on_cancel(std::uint64_t id) {
        (void)id;  // TODO
        return false;
    }
    void halt() {}                                // TODO
    std::int64_t position() const { return 0; }  // TODO
};
