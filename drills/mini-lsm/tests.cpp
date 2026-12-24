#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

using S = std::string;

namespace {
S read(const MiniLsm& db, const S& key) { return db.get(key).value_or("(nothing)"); }
}  // namespace

SAMPLE("the example") {
    MiniLsm db(2);
    db.put("a", "1");
    CHECK_EQ(db.run_count(), 0u);
    db.put("b", "2");
    CHECK_EQ(db.run_count(), 1u);
    db.put("a", "3");
    db.erase("b");
    CHECK_EQ(db.run_count(), 2u);
    CHECK_EQ(db.run_entries(), 4u);
    CHECK_EQ(read(db, "a"), S("3"));
    CHECK_EQ(read(db, "b"), S("(nothing)"));
    db.compact();
    CHECK_EQ(db.run_count(), 1u);
    CHECK_EQ(db.run_entries(), 1u);
    CHECK_EQ(read(db, "a"), S("3"));
    CHECK_EQ(read(db, "b"), S("(nothing)"));
}

TEST("empty") {
    MiniLsm db(4);
    CHECK_EQ(read(db, "x"), S("(nothing)"));
    db.compact();
    CHECK_EQ(db.run_count(), 0u);
}

TEST("rewriting a key doesn't fill the memory table") {
    MiniLsm db(2);
    for (int i = 0; i < 10; ++i) db.put("k", std::to_string(i));
    CHECK_EQ(db.run_count(), 0u);
    CHECK_EQ(read(db, "k"), S("9"));
}

TEST("a tombstone counts, even for an unknown key") {
    MiniLsm db(2);
    db.erase("x");
    db.erase("y");
    CHECK_EQ(db.run_count(), 1u);
    CHECK_EQ(db.run_entries(), 2u);
    db.compact();
    CHECK_EQ(db.run_count(), 0u);
}

TEST("an empty value isn't a tombstone") {
    MiniLsm db(1);
    db.put("k", "");
    CHECK(db.get("k").has_value());
    db.compact();
    CHECK(db.get("k").has_value());
}

TEST("compaction leaves the memory table alone") {
    MiniLsm db(2);
    db.put("a", "1");
    db.put("b", "2");
    db.put("a", "new");
    db.compact();
    CHECK_EQ(db.run_entries(), 2u);
    CHECK_EQ(read(db, "a"), S("new"));
    db.erase("a");
    CHECK_EQ(db.run_count(), 1u);
    CHECK_EQ(read(db, "a"), S("(nothing)"));
    CHECK_EQ(read(db, "b"), S("2"));
}

TEST("matches a map through random operations") {
    std::mt19937 rng(17);
    for (std::size_t limit : {1u, 3u, 8u}) {
        MiniLsm db(limit);
        std::map<S, S> model;
        for (int i = 0; i < 3000; ++i) {
            const S key = "k" + std::to_string(rng() % 30);
            const unsigned op = rng() % 100;
            if (op < 55) {
                db.put(key, std::to_string(i));
                model[key] = std::to_string(i);
            } else if (op < 98) {
                db.erase(key);
                model.erase(key);
            } else {
                db.compact();
                CHECK(db.run_count() <= 1);
                CHECK(db.run_entries() <= 30);
            }
            const S probe = "k" + std::to_string(rng() % 30);
            const auto it = model.find(probe);
            CHECK_EQ(read(db, probe), it == model.end() ? S("(nothing)") : it->second);
        }
    }
}
