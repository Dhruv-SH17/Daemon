#include "solution.hpp"
#include "harness.hpp"
#include <random>

namespace {
std::string text(const Follower& f) {
    std::string s;
    for (const Entry& e : f.log()) s += (s.empty() ? "" : " ") + std::to_string(e.term) + e.command;
    return s;
}
}  // namespace

using S = std::string;

SAMPLE("append, reject a gap, repair a conflict") {
    Follower f;
    CHECK(f.append({1, 0, 0, {{1, "a"}, {1, "b"}}, 0}));
    CHECK_EQ(text(f), S("1a 1b"));
    CHECK(!f.append({1, 3, 1, {{1, "d"}}, 0}));
    CHECK_EQ(text(f), S("1a 1b"));
    CHECK(f.append({2, 1, 1, {{2, "x"}}, 2}));
    CHECK_EQ(text(f), S("1a 2x"));
    CHECK_EQ(f.commit_index(), 2);
    CHECK_EQ(f.term(), 2);
}

TEST("an old leader is refused") {
    Follower f;
    CHECK(f.append({5, 0, 0, {{5, "a"}}, 0}));
    CHECK(!f.append({4, 0, 0, {{4, "z"}}, 1}));
    CHECK_EQ(text(f), S("5a"));
    CHECK_EQ(f.term(), 5);
    CHECK_EQ(f.commit_index(), 0);
}

TEST("a rejected message can still raise the term") {
    Follower f;
    CHECK(!f.append({3, 7, 2, {}, 7}));
    CHECK_EQ(f.term(), 3);
    CHECK_EQ(f.commit_index(), 0);
}

TEST("the previous entry must have the right term") {
    Follower f;
    f.append({1, 0, 0, {{1, "a"}, {1, "b"}}, 0});
    CHECK(!f.append({3, 2, 2, {{3, "c"}}, 3}));
    CHECK_EQ(text(f), S("1a 1b"));
    CHECK_EQ(f.commit_index(), 0);
}

TEST("a late copy of an old message removes nothing") {
    Follower f;
    f.append({1, 0, 0, {{1, "a"}}, 0});
    f.append({1, 1, 1, {{1, "b"}, {1, "c"}}, 3});
    CHECK_EQ(f.commit_index(), 3);
    CHECK(f.append({1, 0, 0, {{1, "a"}}, 0}));
    CHECK(f.append({1, 1, 1, {{1, "b"}}, 1}));
    CHECK_EQ(text(f), S("1a 1b 1c"));
    CHECK_EQ(f.commit_index(), 3);
}

TEST("a heartbeat doesn't commit leftovers from a dead leader") {
    Follower f;
    f.append({1, 0, 0, {{1, "a"}, {1, "old"}, {1, "old"}}, 0});
    CHECK(f.append({2, 1, 1, {}, 3}));
    CHECK_EQ(f.commit_index(), 1);
    CHECK_EQ(text(f), S("1a 1old 1old"));
    CHECK(f.append({2, 1, 1, {{2, "b"}}, 3}));
    CHECK_EQ(text(f), S("1a 2b"));
    CHECK_EQ(f.commit_index(), 2);
}

TEST("a conflict in the middle of the new entries") {
    Follower f;
    f.append({2, 0, 0, {{1, "a"}, {1, "b"}, {2, "c"}, {2, "d"}}, 1});
    CHECK(f.append({3, 1, 1, {{1, "b"}, {3, "e"}, {3, "f"}}, 1}));
    CHECK_EQ(text(f), S("1a 1b 3e 3f"));
}

TEST("messages lost, repeated and reordered still converge") {
    std::mt19937 rng(9);
    for (int round = 0; round < 200; ++round) {
        std::vector<Entry> leader;
        std::uint64_t term = 1;
        for (int i = 0; i < 20; ++i) leader.push_back({term += rng() % 2, "c" + std::to_string(i)});
        Follower f;
        std::uint64_t acked = 0;
        for (int step = 0; step < 100; ++step) {
            const std::uint64_t prev = rng() % 20;
            const std::uint64_t n = rng() % (21 - prev);
            const auto from = leader.begin() + static_cast<std::ptrdiff_t>(prev);
            const bool ok = f.append({term, prev, prev ? leader[prev - 1].term : 0, {from, from + static_cast<std::ptrdiff_t>(n)}, acked});
            CHECK_EQ(ok, prev <= std::max<std::uint64_t>(acked, 0));
            if (ok) acked = std::max(acked, prev + n);
            CHECK_EQ(f.log().size(), acked);
            CHECK(f.commit_index() <= acked);
        }
        for (std::size_t i = 0; i < f.log().size(); ++i) CHECK_EQ(f.log()[i].command, leader[i].command);
    }
}
