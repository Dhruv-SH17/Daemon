#include "solution.hpp"
#include "harness.hpp"
SAMPLE("the example") {
    Reno r(1000, 2000, 4000);
    r.on_ack(1000);
    CHECK_EQ(r.cwnd(), 3000u);
    r.on_ack(1000);
    CHECK_EQ(r.cwnd(), 4000u);
    for (int i = 0; i < 4; ++i) r.on_ack(1000);
    CHECK_EQ(r.cwnd(), 5000u);
    CHECK(r.on_duplicate_ack(5000) == Action::none);
    CHECK(r.on_duplicate_ack(5000) == Action::none);
    CHECK_EQ(r.cwnd(), 5000u);
    CHECK(r.on_duplicate_ack(5000) == Action::fast_retransmit);
    CHECK_EQ(r.ssthresh(), 2500u);
    CHECK_EQ(r.cwnd(), 5500u);
    CHECK(r.in_recovery());
    r.on_ack(5000);
    CHECK_EQ(r.cwnd(), 2500u);
    CHECK(!r.in_recovery());
}

SAMPLE("a timeout starts again from one segment") {
    Reno r(1000, 16000, 8000);
    r.on_timeout(16000);
    CHECK_EQ(r.cwnd(), 1000u);
    CHECK_EQ(r.ssthresh(), 8000u);
}

TEST("slow start doubles the window each round trip") {
    Reno r(1000, 1000, 1'000'000);
    for (std::uint32_t expected = 2000; expected <= 64000; expected *= 2) {
        const std::uint32_t segments = r.cwnd() / 1000;
        for (std::uint32_t i = 0; i < segments; ++i) r.on_ack(1000);
        CHECK_EQ(r.cwnd(), expected);
    }
}

TEST("slow start counts at most one segment per acknowledgement") {
    Reno r(1000, 2000, 50000);
    r.on_ack(2000);
    CHECK_EQ(r.cwnd(), 3000u);
    r.on_ack(10);
    CHECK_EQ(r.cwnd(), 3010u);
}

TEST("congestion avoidance adds one segment per window") {
    Reno r(1000, 10000, 10000);
    for (std::uint32_t w = 10; w < 30; ++w) {
        for (std::uint32_t i = 0; i + 1 < w; ++i) {
            r.on_ack(1000);
            CHECK_EQ(r.cwnd(), w * 1000);
        }
        r.on_ack(1000);
        CHECK_EQ(r.cwnd(), (w + 1) * 1000);
    }
}

TEST("the leftover is carried over") {
    Reno r(1000, 4000, 4000);
    r.on_ack(3000);
    r.on_ack(3000);  // the counter reaches 6000, leaving 2000
    CHECK_EQ(r.cwnd(), 5000u);
    r.on_ack(3000);
    CHECK_EQ(r.cwnd(), 6000u);
}

TEST("new data between duplicates resets the count") {
    Reno r(1000, 10000, 5000);
    for (int i = 0; i < 5; ++i) {
        CHECK(r.on_duplicate_ack(10000) == Action::none);
        CHECK(r.on_duplicate_ack(10000) == Action::none);
        r.on_ack(100);
    }
    CHECK_EQ(r.cwnd(), 10000u);
    CHECK(!r.in_recovery());
}

TEST("later duplicates inflate the window, and never retransmit again") {
    Reno r(1000, 10000, 5000);
    r.on_duplicate_ack(10000);
    r.on_duplicate_ack(10000);
    CHECK(r.on_duplicate_ack(10000) == Action::fast_retransmit);
    CHECK_EQ(r.cwnd(), 8000u);
    for (std::uint32_t i = 1; i <= 6; ++i) {
        CHECK(r.on_duplicate_ack(10000) == Action::none);
        CHECK_EQ(r.cwnd(), 8000u + i * 1000);
        CHECK_EQ(r.ssthresh(), 5000u);
    }
    r.on_ack(10000);
    CHECK_EQ(r.cwnd(), 5000u);
}

TEST("the threshold uses bytes in flight, and has a floor") {
    Reno r(1000, 100000, 5000);
    r.on_timeout(9000);
    CHECK_EQ(r.ssthresh(), 4500u);
    r.on_timeout(1000);
    CHECK_EQ(r.ssthresh(), 2000u);
}

TEST("a timeout clears everything") {
    Reno r(1000, 10000, 5000);
    for (int i = 0; i < 3; ++i) r.on_duplicate_ack(10000);
    r.on_timeout(10000);
    CHECK(!r.in_recovery());
    CHECK_EQ(r.cwnd(), 1000u);
    r.on_ack(1000);
    CHECK_EQ(r.cwnd(), 2000u);
    r.on_duplicate_ack(2000);
    r.on_duplicate_ack(2000);
    r.on_timeout(2000);
    CHECK(r.on_duplicate_ack(1000) == Action::none);
    CHECK_EQ(r.cwnd(), 1000u);
}
