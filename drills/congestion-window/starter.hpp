#pragma once
#include <cstdint>

enum class Action { none, fast_retransmit };

class Reno {
public:
    Reno(std::uint32_t mss, std::uint32_t cwnd, std::uint32_t ssthresh) {
        (void)mss, (void)cwnd, (void)ssthresh;  // TODO
    }

    void on_ack(std::uint32_t bytes_acked) { (void)bytes_acked; }  // TODO

    Action on_duplicate_ack(std::uint32_t bytes_in_flight) {
        (void)bytes_in_flight;  // TODO
        return Action::none;
    }

    void on_timeout(std::uint32_t bytes_in_flight) { (void)bytes_in_flight; }  // TODO

    std::uint32_t cwnd() const { return 0; }       // TODO
    std::uint32_t ssthresh() const { return 0; }   // TODO
    bool in_recovery() const { return false; }     // TODO
};
