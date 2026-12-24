#pragma once
#include <algorithm>
#include <cmath>

class RtoEstimator {
public:
    RtoEstimator(double min_rto_ms, double max_rto_ms) : min_(min_rto_ms), max_(max_rto_ms) { set(1000); }

    void on_ack(double rtt_ms, bool was_retransmitted) {
        if (was_retransmitted) return;  // Karn's rule: the sample is ambiguous
        if (first_) {
            srtt_ = rtt_ms;
            rttvar_ = rtt_ms / 2;
            first_ = false;
        } else {
            rttvar_ = 0.75 * rttvar_ + 0.25 * std::abs(srtt_ - rtt_ms);  // uses the old srtt_
            srtt_ = 0.875 * srtt_ + 0.125 * rtt_ms;
        }
        set(srtt_ + 4 * rttvar_);
    }

    void on_timeout() { set(rto_ * 2); }

    double rto_ms() const { return rto_; }

private:
    void set(double rto) { rto_ = std::clamp(rto, min_, max_); }

    double min_, max_;
    double srtt_ = 0, rttvar_ = 0, rto_ = 0;
    bool first_ = true;
};
