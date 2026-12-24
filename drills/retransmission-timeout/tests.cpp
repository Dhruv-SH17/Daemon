#include "solution.hpp"
#include "harness.hpp"
SAMPLE("the example") {
    RtoEstimator e(1, 60000);
    CHECK_NEAR(e.rto_ms(), 1000, 1e-6);
    e.on_ack(100, false);
    CHECK_NEAR(e.rto_ms(), 300, 1e-6);
    e.on_ack(100, false);
    CHECK_NEAR(e.rto_ms(), 250, 1e-6);
    e.on_ack(180, false);
    CHECK_NEAR(e.rto_ms(), 302.5, 1e-6);
    e.on_timeout();
    CHECK_NEAR(e.rto_ms(), 605, 1e-6);
}

SAMPLE("ambiguous samples are ignored") {
    RtoEstimator e(1, 60000);
    e.on_ack(5, true);
    CHECK_NEAR(e.rto_ms(), 1000, 1e-6);
    e.on_ack(100, false);
    CHECK_NEAR(e.rto_ms(), 300, 1e-6);
    e.on_ack(9999, true);
    CHECK_NEAR(e.rto_ms(), 300, 1e-6);
}

TEST("backoff lasts until a usable sample") {
    RtoEstimator e(1, 60000);
    e.on_ack(100, false);
    e.on_timeout();
    e.on_timeout();
    CHECK_NEAR(e.rto_ms(), 1200, 1e-6);
    e.on_ack(100, true);
    CHECK_NEAR(e.rto_ms(), 1200, 1e-6);
    e.on_ack(100, false);
    CHECK_NEAR(e.rto_ms(), 250, 1e-6);
}

TEST("limits") {
    RtoEstimator e(200, 5000);
    for (int i = 0; i < 50; ++i) e.on_ack(1, false);
    CHECK_NEAR(e.rto_ms(), 200, 1e-6);
    e.on_timeout();
    CHECK_NEAR(e.rto_ms(), 400, 1e-6);
    for (int i = 0; i < 20; ++i) e.on_timeout();
    CHECK_NEAR(e.rto_ms(), 5000, 1e-6);
    CHECK_NEAR(RtoEstimator(2000, 5000).rto_ms(), 2000, 1e-6);
    CHECK_NEAR(RtoEstimator(1, 500).rto_ms(), 500, 1e-6);
}

TEST("a long run matches the formula") {
    RtoEstimator e(0.001, 1e9);
    double srtt = 0, var = 0;
    for (int i = 0; i < 500; ++i) {
        const double r = 10 + (i * 37) % 23;
        if (i == 0) { srtt = r; var = r / 2; }
        else { const double d = srtt > r ? srtt - r : r - srtt; var += (d - var) / 4; srtt += (r - srtt) / 8; }
        e.on_ack(r, false);
        CHECK_NEAR(e.rto_ms(), srtt + 4 * var, 1e-6);
    }
}
