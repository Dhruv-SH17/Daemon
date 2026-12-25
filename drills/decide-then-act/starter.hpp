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
inline std::optional<long> decide_hedge(long position, long limit) {
    (void)position, (void)limit;
    return std::nullopt;  // TODO
}

inline void hedge(Broker& broker) {
    long pos = broker.position();
    if (pos > broker.limit() || pos < -broker.limit()) {
        long excess = pos > 0 ? pos - broker.limit() : pos + broker.limit();
        long qty = excess / 100 * 100;
        if (qty != 0) {
            if (qty > 0) broker.log("selling");
            else broker.log("buying");
            broker.send(-qty);
        }
    }
}
