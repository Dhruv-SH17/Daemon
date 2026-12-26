#include "solution.hpp"
#include "harness.hpp"
#include <limits>
#include <optional>
#include <random>
#include <string>

namespace {
constexpr auto lowest = std::numeric_limits<std::int64_t>::min(), highest = std::numeric_limits<std::int64_t>::max();

std::string read(const Document& doc) {
    std::string s;
    for (std::int64_t k = 0; k < doc.size(); ++k) s += doc.at(k).value_or('?');
    return s;
}
}

SAMPLE("the example") {
    Document doc;
    CHECK(doc.insert(0, "abcd"));
    CHECK(doc.copy(1, 2, 4));
    CHECK_EQ(read(doc), "abcdbc");
    CHECK(doc.insert(1, "X"));
    CHECK_EQ(read(doc), "aXbcdbc");
    CHECK_EQ(doc.at(1).value_or('?'), 'X');
    CHECK_EQ(doc.at(5).value_or('?'), 'b');
}

SAMPLE("pasting into the part that's being copied") {
    Document doc;
    doc.insert(0, "abcd");
    CHECK(doc.copy(0, 4, 2));
    CHECK_EQ(read(doc), "ababcdcd");
}

SAMPLE("edits that don't fit change nothing") {
    Document doc;
    CHECK_EQ(doc.size(), 0);
    CHECK(!doc.insert(1, "x"));
    CHECK(doc.insert(0, "abc"));
    CHECK(!doc.insert(-1, "x"));
    CHECK(!doc.insert(4, "x"));
    CHECK(!doc.copy(-1, 1, 0));
    CHECK(!doc.copy(0, -1, 0));
    CHECK(!doc.copy(2, 2, 0));
    CHECK(!doc.copy(0, 1, 4));
    CHECK(!doc.copy(0, 1, -1));
    CHECK_EQ(read(doc), "abc");
    CHECK(!doc.at(-1));
    CHECK(!doc.at(3));
}

TEST("empty edits") {
    Document doc;
    CHECK(doc.insert(0, ""));
    CHECK(doc.copy(0, 0, 0));
    CHECK_EQ(doc.size(), 0);
    CHECK(!doc.at(0));
    doc.insert(0, "abc");
    CHECK(doc.copy(3, 0, 1));
    CHECK(doc.insert(3, ""));
    CHECK(!doc.copy(4, 0, 0));
    CHECK(!doc.insert(4, ""));
    CHECK_EQ(read(doc), "abc");
}

TEST("extreme numbers") {
    Document doc;
    doc.insert(0, "abc");
    for (const std::int64_t bad : {lowest, highest}) {
        CHECK(!doc.insert(bad, "x"));
        CHECK(!doc.copy(bad, 1, 0));
        CHECK(!doc.copy(1, bad, 0));
        CHECK(!doc.copy(0, 1, bad));
        CHECK(!doc.copy(bad, bad, bad));
        CHECK(!doc.at(bad));
    }
    CHECK_EQ(read(doc), "abc");
}

TEST("the text is kept, not just looked at") {
    Document doc;
    {
        std::string text(100, 'q');
        doc.insert(0, text);
        text.assign(100, 'z');
    }
    CHECK_EQ(read(doc), std::string(100, 'q'));
}

TEST("random edits match a plain string") {
    std::mt19937 rng(23);
    for (int round = 0; round < 60; ++round) {
        Document doc;
        std::string model;
        char next = 'a';
        for (int step = 0; step < 25; ++step) {
            const auto n = static_cast<std::int64_t>(model.size());
            const std::int64_t to = static_cast<std::int64_t>(rng() % (n + 3)) - 1;
            if (n == 0 || n > 1500 || rng() % 2) {
                const std::string text(rng() % 4, next);
                next = next == 'z' ? 'a' : static_cast<char>(next + 1);
                const bool fits = to >= 0 && to <= n;
                CHECK_EQ(doc.insert(to, text), fits);
                if (fits) model.insert(to, text);
            } else {
                const std::int64_t from = rng() % n, length = rng() % (n + 1);
                const bool fits = to >= 0 && to <= n && from + length <= n;
                CHECK_EQ(doc.copy(from, length, to), fits);
                if (fits) model.insert(to, model.substr(from, length));
            }
            CHECK_EQ(doc.size(), model.size());
        }
        CHECK_EQ(read(doc), model);
    }
}
