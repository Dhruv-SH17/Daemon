#pragma once
#include <optional>
#include <string_view>

struct Broker {  // given, don't change it
    virtual ~Broker() = default;
    virtual long position() = 0;
    virtual long limit() = 0;
    virtual void log(std::string_view text) = 0;
    virtual void send(long qty) = 0;
};

// The order to send, or nothing. Buys are positive. It has no side effects.
constexpr std::optional<long> decide_hedge(long position, long limit) {
    constexpr long lot = 100;
    long excess = 0;
    if (position > limit) excess = position - limit;
    if (position < -limit) excess = position + limit;
    const long qty = excess / lot * lot;  // whole lots, rounded towards zero
    if (qty == 0) return std::nullopt;
    return -qty;
}

inline void hedge(Broker& broker) {
    const long position = broker.position();
    const long limit = broker.limit();
    if (const auto order = decide_hedge(position, limit)) {
        broker.log(*order < 0 ? "selling" : "buying");
        broker.send(*order);
    }
}
