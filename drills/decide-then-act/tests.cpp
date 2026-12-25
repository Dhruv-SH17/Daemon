#include "solution.hpp"
#include "harness.hpp"

long order(long position, long limit) {  // 0 for no order
    const std::optional<long> q = decide_hedge(position, limit);
    CHECK_MSG(q != 0, "decide_hedge returned an order for 0");
    return q.value_or(0);
}

struct Fake : Broker {
    long pos, lim;
    int reads_pos = 0, reads_lim = 0;
    std::string acts;
    Fake(long p, long l) : pos(p), lim(l) {}
    long position() override { ++reads_pos; return pos; }
    long limit() override { ++reads_lim; return lim; }
    void log(std::string_view text) override { acts += "[" + std::string(text) + "]"; }
    void send(long qty) override { acts += "[send " + std::to_string(qty) + "]"; }
};

SAMPLE("the examples") {
    CHECK_EQ(order(1250, 1000), -200);
    CHECK_EQ(order(-1250, 1000), 200);
    CHECK_EQ(order(1050, 1000), 0);
}

SAMPLE("hedge logs, then sends") {
    Fake a(1250, 1000), b(-1250, 1000);
    hedge(a);
    hedge(b);
    CHECK_EQ(a.acts, std::string("[selling][send -200]"));
    CHECK_EQ(b.acts, std::string("[buying][send 200]"));
}

TEST("edges of the limit and of a lot") {
    CHECK_EQ(order(1000, 1000), 0);
    CHECK_EQ(order(1099, 1000), 0);
    CHECK_EQ(order(1100, 1000), -100);
    CHECK_EQ(order(-1099, 1000), 0);
    CHECK_EQ(order(-1100, 1000), 100);
    CHECK_EQ(order(0, 0), 0);
    CHECK_EQ(order(100, 0), -100);
    CHECK_EQ(order(-199, 0), 100);
}

TEST("the same as the old code everywhere") {
    for (long limit : {0L, 50L, 100L, 1000L})
        for (long pos = -1500; pos <= 1500; ++pos) {
            long want = 0;
            if (pos > limit || pos < -limit) want = -((pos > 0 ? pos - limit : pos + limit) / 100 * 100);
            CHECK_EQ(order(pos, limit), want);
        }
}

TEST("no order means no log") {
    for (long pos : {0L, 1000L, 1050L, -1050L}) {
        Fake f(pos, 1000);
        hedge(f);
        CHECK_EQ(f.acts, std::string(""));
    }
}

TEST("each value is read once") {
    for (long pos : {0L, 1250L, -1250L}) {
        Fake f(pos, 1000);
        hedge(f);
        CHECK_EQ(f.reads_pos, 1);
        CHECK_EQ(f.reads_lim, 1);
    }
}
