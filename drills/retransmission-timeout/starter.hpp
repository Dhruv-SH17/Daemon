#pragma once

class RtoEstimator {
public:
    RtoEstimator(double min_rto_ms, double max_rto_ms) {
        (void)min_rto_ms, (void)max_rto_ms;  // TODO
    }

    void on_ack(double rtt_ms, bool was_retransmitted) {
        (void)rtt_ms, (void)was_retransmitted;  // TODO
    }

    void on_timeout() {}  // TODO

    double rto_ms() const { return 0; }  // TODO
};
