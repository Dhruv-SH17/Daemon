#include "solution.hpp"
#include "harness.hpp"

static const std::vector<Msg> kFeed{{'Q', 100, 5}, {'T', 101, 20}, {'X', 0, 0}, {'T', 102, 30}, {'Q', 99, 1}};

struct Volume : FeedHandler<Volume> {
    int total = 0;
    void on_trade(const Msg& m) { total += m.qty; }
};
struct Recorder : FeedHandler<Recorder> {
    std::string log;
    void on_trade(const Msg& m) { log += "T" + std::to_string(m.price) + " "; }
    void on_quote(const Msg& m) { log += "Q" + std::to_string(m.price) + " "; }
};
struct Silent : FeedHandler<Silent> {};

SAMPLE("one hook") {
    Volume v;
    CHECK_EQ(v.process(kFeed), 4);
    CHECK_EQ(v.total, 50);
}

SAMPLE("both hooks, in order") {
    Recorder r;
    r.process(kFeed);
    CHECK_EQ(r.log, std::string("Q100 T101 T102 Q99 "));
}

TEST("no hooks") {
    Silent s;
    CHECK_EQ(s.process(kFeed), 4);
    CHECK_EQ(s.process({}), 0);
}

TEST("state builds up over several batches") {
    Volume v;
    v.process(kFeed);
    v.process(kFeed);
    CHECK_EQ(v.total, 100);
}

TEST("no vtable pointer") {
    CHECK(std::is_empty_v<Silent>);
    CHECK(!std::is_polymorphic_v<Volume>);
    CHECK_EQ(sizeof(Volume), sizeof(int));
}
