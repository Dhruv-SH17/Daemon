#include "solution.hpp"
#include "harness.hpp"

using i64 = std::int64_t;

struct Expect {
    std::string first;  // the first check that failed
    void operator()(bool ok, std::string_view what = "") {
        if (!ok && first.empty()) first = what.empty() ? "a check without a name" : what;
    }
};

// The first check that rejects this version, or nothing if they all pass.
template <class Version> std::string verdict() {
    Expect expect;
    try {
        check_position_keeper<Version>(expect);
    } catch (...) {
        if (expect.first.empty()) return "an exception escaped from your checks";
    }
    return expect.first;
}
template <class Version> void accepts() {
    const std::string why = verdict<Version>();
    CHECK_MSG(why.empty(), "your checks reject a correct version. The first to fail: " + why);
}
template <class Version> void catches(const char* hint) {
    CHECK_MSG(!verdict<Version>().empty(), std::string("your checks accept this broken version. Think about ") + hint);
}

// Keeps the total cost of the open units. `Mistake` is 0 for the correct version.
template <int Mistake> class Keeper {
public:
    void fill(i64 qty, i64 price) {
        if (qty == 0) {
            if (Mistake == 10 && pos_ != 0) avg_ = static_cast<double>(price);
            return;
        }
        if (Mistake == 8 && price <= 0) return;
        if (pos_ == 0 || (pos_ > 0) == (qty > 0)) {
            const double total = avg_ * static_cast<double>(pos_) + static_cast<double>(price) * static_cast<double>(qty);
            avg_ = total / static_cast<double>(pos_ + qty);
            if (Mistake == 6) avg_ = static_cast<double>(price);
            if (Mistake == 9) avg_ = std::trunc(avg_);
            pos_ += qty;
            return;
        }
        const i64 closed = std::min(std::abs(qty), std::abs(pos_));
        const double gain = (static_cast<double>(price) - avg_) * static_cast<double>(Mistake == 5 ? std::abs(qty) : closed);
        const double profit = pos_ > 0 || Mistake == 1 ? gain : -gain;
        realised_ = Mistake == 7 ? profit : realised_ + profit;
        const i64 before = pos_;
        pos_ += qty;
        if (pos_ == 0) {
            if (Mistake != 4) avg_ = 0;
        } else if ((pos_ > 0) != (before > 0)) {
            if (Mistake != 2) avg_ = static_cast<double>(price);
        } else if (Mistake == 3) {
            avg_ = (avg_ * static_cast<double>(before) + static_cast<double>(price) * static_cast<double>(qty)) / static_cast<double>(pos_);
        }
    }
    i64 position() const { return pos_; }
    double average_price() const { return avg_; }
    double realised() const { return realised_; }

private:
    i64 pos_ = 0;
    double avg_ = 0, realised_ = 0;
};

// Correct, and built differently: it keeps cash and cost, and works the rest out.
class ByCost {
public:
    void fill(i64 qty, i64 price) {
        while (qty != 0) {
            const bool closing = pos_ != 0 && (pos_ > 0) != (qty > 0);
            const i64 part = closing ? (qty > 0 ? std::min(qty, -pos_) : std::max(qty, -pos_)) : qty;
            const long double value = static_cast<long double>(part) * static_cast<long double>(price);
            const long double cost = closing ? cost_ * static_cast<long double>(part) / static_cast<long double>(pos_) : value;
            cash_ -= value;
            cost_ += cost;
            pos_ += part;
            if (pos_ == 0) cost_ = 0;
            qty -= part;
        }
    }
    i64 position() const { return pos_; }
    double average_price() const { return pos_ ? static_cast<double>(cost_ / static_cast<long double>(pos_)) : 0; }
    double realised() const { return static_cast<double>(cash_ + cost_); }

private:
    i64 pos_ = 0;
    long double cost_ = 0, cash_ = 0;
};

SAMPLE("accepts a correct version") { accepts<Keeper<0>>(); }
SAMPLE("catches version 1") { catches<Keeper<1>>("which side the position is on"); }
TEST("accepts another correct version") { accepts<ByCost>(); }
TEST("catches version 2") { catches<Keeper<2>>("a fill that's larger than the position"); }
TEST("catches version 3") { catches<Keeper<3>>("the units that are left after a sale"); }
TEST("catches version 4") { catches<Keeper<4>>("what a flat keeper shows"); }
TEST("catches version 5") { catches<Keeper<5>>("how many units a large fill closes"); }
TEST("catches version 6") { catches<Keeper<6>>("buying more at a different price"); }
TEST("catches version 7") { catches<Keeper<7>>("profit from more than one sale"); }
TEST("catches version 8") { catches<Keeper<8>>("the full range of prices"); }
TEST("catches version 9") { catches<Keeper<9>>("averages that don't come out evenly"); }
TEST("catches version 10") { catches<Keeper<10>>("a fill that should do nothing"); }
