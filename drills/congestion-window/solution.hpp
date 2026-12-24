#pragma once
#include <algorithm>
#include <cstdint>

enum class Action { none, fast_retransmit };

class Reno {
public:
    Reno(std::uint32_t mss, std::uint32_t cwnd, std::uint32_t ssthresh) : mss_(mss), cwnd_(cwnd), ssthresh_(ssthresh) {}

    void on_ack(std::uint32_t bytes_acked) {
        duplicates_ = 0;
        if (recovering_) {
            recovering_ = false;
            cwnd_ = ssthresh_;  // drop the temporary inflation
            acked_ = 0;
        } else if (cwnd_ < ssthresh_) {
            cwnd_ += std::min(bytes_acked, mss_);
        } else {
            acked_ += bytes_acked;
            if (acked_ >= cwnd_) {
                acked_ -= cwnd_;
                cwnd_ += mss_;
            }
        }
    }

    Action on_duplicate_ack(std::uint32_t bytes_in_flight) {
        if (recovering_) {
            cwnd_ += mss_;  // another segment has left the network
            return Action::none;
        }
        if (++duplicates_ < 3) return Action::none;
        reduce_threshold(bytes_in_flight);
        cwnd_ = ssthresh_ + 3 * mss_;
        recovering_ = true;
        return Action::fast_retransmit;
    }

    void on_timeout(std::uint32_t bytes_in_flight) {
        reduce_threshold(bytes_in_flight);
        cwnd_ = mss_;
        recovering_ = false;
        duplicates_ = 0;
        acked_ = 0;
    }

    std::uint32_t cwnd() const { return cwnd_; }
    std::uint32_t ssthresh() const { return ssthresh_; }
    bool in_recovery() const { return recovering_; }

private:
    void reduce_threshold(std::uint32_t in_flight) { ssthresh_ = std::max(in_flight / 2, 2 * mss_); }

    std::uint32_t mss_, cwnd_, ssthresh_;
    std::uint32_t acked_ = 0;  // bytes acknowledged since the last increase
    int duplicates_ = 0;
    bool recovering_ = false;
};
