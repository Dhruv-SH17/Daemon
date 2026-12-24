#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>

SAMPLE("the example") {
    SymbolTrie t;
    CHECK(t.insert("GO"));
    CHECK(t.insert("GOOG"));
    CHECK(t.insert("GOOGL"));
    CHECK(t.contains("GOOG"));
    CHECK(!t.contains("GOO"));
    CHECK_EQ(t.count_prefix("GOO"), 2);
    CHECK_EQ(t.longest_match("GOOGX"), std::string_view("GOOG"));
}

SAMPLE("a duplicate changes nothing") {
    SymbolTrie t;
    CHECK(t.insert("VOD"));
    CHECK(!t.insert("VOD"));
    CHECK_EQ(t.count_prefix("V"), 1);
    CHECK_EQ(t.count_prefix(""), 1);
}

TEST("an empty trie, and empty arguments") {
    SymbolTrie t;
    CHECK(!t.contains("A"));
    CHECK_EQ(t.count_prefix(""), 0);
    CHECK_EQ(t.count_prefix("A"), 0);
    CHECK_EQ(t.longest_match("ABC"), std::string_view(""));
    t.insert("A");
    CHECK(!t.contains(""));
    CHECK_EQ(t.longest_match(""), std::string_view(""));
}

TEST("a symbol inserted after a longer one") {
    SymbolTrie t;
    t.insert("BRKB");
    CHECK(!t.contains("BRK"));
    CHECK(t.insert("BRK"));
    CHECK(t.contains("BRK"));
    CHECK_EQ(t.count_prefix("BRK"), 2);
    CHECK_EQ(t.longest_match("BRKA"), std::string_view("BRK"));
    CHECK_EQ(t.longest_match("BR"), std::string_view(""));
}

TEST("matches a reference on random symbols") {
    std::mt19937 rng(3);
    auto word = [&](std::size_t max) {
        std::string s(1 + rng() % max, 'A');
        for (char& c : s) c = static_cast<char>("ABYZ"[rng() % 4]);
        return s;
    };
    SymbolTrie t;
    std::set<std::string> ref;
    for (int i = 0; i < 1500; ++i) {
        const std::string s = word(5);
        CHECK_EQ(t.insert(s), ref.insert(s).second);
        const std::string q = word(7);
        CHECK_EQ(t.contains(q), ref.count(q) == 1);
        std::size_t starts = 0;
        std::string best;
        for (const auto& r : ref) {
            starts += r.compare(0, q.size(), q) == 0;
            if (q.compare(0, r.size(), r) == 0 && r.size() > best.size()) best = r;
        }
        CHECK_EQ(t.count_prefix(q), starts);
        CHECK_EQ(std::string(t.longest_match(q)), best);
    }
}
