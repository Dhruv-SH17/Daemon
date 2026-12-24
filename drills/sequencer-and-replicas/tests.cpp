#include "solution.hpp"
#include "harness.hpp"
#include <random>

namespace {
std::string gap(const std::optional<Gap>& g) {
    return g ? std::to_string(g->first) + "-" + std::to_string(g->last) : "none";
}
std::string seqs(const std::vector<Message>& ms) {
    std::string s;
    for (const Message& m : ms) s += std::to_string(m.seq) + " ";
    return s;
}
}  // namespace

using S = std::string;

SAMPLE("a message arrives early") {
    Sequencer s;
    const Message m1 = s.publish(5), m2 = s.publish(7), m3 = s.publish(9);
    CHECK_EQ(m1.seq, 1);
    CHECK_EQ(m3.seq, 3);
    CHECK_EQ(m3.value, 9);
    Replica r;
    CHECK_EQ(gap(r.receive(m1)), S("none"));
    CHECK_EQ(gap(r.receive(m3)), S("2-2"));
    CHECK_EQ(r.applied(), 1);
    CHECK_EQ(gap(r.receive(m2)), S("none"));
    CHECK_EQ(r.applied(), 3);
    CHECK_EQ(r.state(), (5u * 31 + 7) * 31 + 9);
}

TEST("replay") {
    Sequencer s;
    CHECK_EQ(seqs(s.replay(1, 5)), S(""));
    for (int i = 1; i <= 5; ++i) s.publish(i * 10);
    CHECK_EQ(seqs(s.replay(2, 4)), S("2 3 4 "));
    CHECK_EQ(seqs(s.replay(4, 99)), S("4 5 "));
    CHECK_EQ(seqs(s.replay(6, 9)), S(""));
    CHECK_EQ(seqs(s.replay(4, 3)), S(""));
    CHECK_EQ(s.replay(3, 3)[0].value, 30);
}

TEST("duplicates are applied once") {
    Replica r;
    r.receive({1, 4});
    CHECK_EQ(gap(r.receive({1, 4})), S("none"));
    CHECK_EQ(gap(r.receive({3, 6})), S("2-2"));
    CHECK_EQ(gap(r.receive({3, 6})), S("2-2"));
    CHECK_EQ(gap(r.receive({1, 4})), S("2-2"));
    r.receive({2, 5});
    CHECK_EQ(r.applied(), 3);
    CHECK_EQ(r.state(), (4u * 31 + 5) * 31 + 6);
}

TEST("several gaps are reported one at a time") {
    Replica r;
    CHECK_EQ(gap(r.receive({4, 1})), S("1-3"));
    CHECK_EQ(gap(r.receive({8, 1})), S("1-3"));
    CHECK_EQ(gap(r.receive({2, 1})), S("1-1"));
    CHECK_EQ(gap(r.receive({1, 1})), S("3-3"));
    CHECK_EQ(gap(r.receive({3, 1})), S("5-7"));
    CHECK_EQ(r.applied(), 4);
}

TEST("a replica that starts late catches up by replay") {
    Sequencer s;
    for (int i = 0; i < 50; ++i) s.publish(i);
    Replica primary, late;
    for (const Message& m : s.replay(1, 50)) primary.receive(m);
    const auto g = late.receive(s.publish(-7));
    primary.receive(s.replay(51, 51)[0]);
    CHECK_EQ(gap(g), S("1-50"));
    for (const Message& m : s.replay(g->first, g->last)) late.receive(m);
    CHECK_EQ(late.applied(), 51);
    CHECK_EQ(late.state(), primary.state());
}

TEST("lossy, reordered delivery with replay reaches the same state") {
    std::mt19937 rng(23);
    for (int round = 0; round < 100; ++round) {
        Sequencer s;
        std::vector<Message> sent;
        for (int i = 0; i < 100; ++i) sent.push_back(s.publish(static_cast<std::int64_t>(rng() % 1000) - 500));
        Replica exact, lossy;
        for (const Message& m : sent) exact.receive(m);
        std::vector<Message> net;
        for (const Message& m : sent) for (unsigned c = rng() % 3; c > 0; --c) net.push_back(m);
        std::shuffle(net.begin(), net.end(), rng);
        std::optional<Gap> g;
        for (const Message& m : net) g = lossy.receive(m);
        for (int i = 0; g && i < 200; ++i) {
            const auto missing = s.replay(g->first, g->last);
            for (const Message& m : missing) g = lossy.receive(m);
        }
        for (const Message& m : s.replay(lossy.applied() + 1, 100)) lossy.receive(m);
        CHECK_EQ(lossy.applied(), 100);
        CHECK_EQ(lossy.state(), exact.state());
    }
}
