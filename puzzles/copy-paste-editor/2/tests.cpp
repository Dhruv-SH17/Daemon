#include "solution.hpp"
#include "harness.hpp"
#include <cstdlib>
#include <limits>
#include <malloc.h>
#include <new>
#include <optional>
#include <random>
#include <string>

// Stops a solution that tries to build the document before it takes all the computer's memory.
#pragma GCC diagnostic ignored "-Wmismatched-new-delete"
static std::size_t in_use = 0;
static void* take(std::size_t n) {
    constexpr std::size_t limit = std::size_t{256} << 20;
    if (n > limit || in_use + n > limit) jh::fail(0, "more than 256 MB of memory in use");
    void* p = std::malloc(n ? n : 1);
    if (!p) throw std::bad_alloc{};
    in_use += malloc_usable_size(p);
    return p;
}
static void give_back(void* p) noexcept {
    if (p) in_use -= malloc_usable_size(p);
    std::free(p);
}
void* operator new(std::size_t n) { return take(n); }
void* operator new[](std::size_t n) { return take(n); }
void operator delete(void* p) noexcept { give_back(p); }
void operator delete(void* p, std::size_t) noexcept { give_back(p); }
void operator delete[](void* p) noexcept { give_back(p); }
void operator delete[](void* p, std::size_t) noexcept { give_back(p); }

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
    doc.insert(0, "abc");
    for (int i = 0; i < 58; ++i) CHECK(doc.copy(0, doc.size(), doc.size()));
    CHECK_EQ(doc.size(), 864'691'128'455'135'232);
    CHECK_EQ(doc.at(864'691'128'455'135'231).value_or('?'), 'c');
    CHECK_EQ(doc.at(0).value_or('?'), 'a');
    CHECK(!doc.at(864'691'128'455'135'232));
}

SAMPLE("small documents work as before") {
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

TEST("every position in a doubled document") {
    const std::string word = "abcdefg";
    Document doc;
    doc.insert(0, word);
    for (int i = 0; i < 57; ++i) doc.copy(0, doc.size(), doc.size());
    std::mt19937_64 rng(31);
    for (int i = 0; i < 2000; ++i) {
        const auto k = static_cast<std::int64_t>(rng() % static_cast<std::uint64_t>(doc.size()));
        CHECK_EQ(doc.at(k).value_or('?'), word[k % 7]);
    }
    CHECK(!doc.copy(1, doc.size(), 0));
    CHECK(!doc.copy(highest, highest, 0));
    CHECK(!doc.insert(doc.size() + 1, "x"));
    // Typing in the middle pushes everything after it.
    const std::int64_t middle = doc.size() / 14 * 7;
    CHECK(doc.insert(middle, "XYZ"));
    CHECK_EQ(doc.at(middle - 1).value_or('?'), 'g');
    CHECK_EQ(doc.at(middle).value_or('?'), 'X');
    CHECK_EQ(doc.at(middle + 2).value_or('?'), 'Z');
    CHECK_EQ(doc.at(middle + 3).value_or('?'), 'a');
    CHECK_EQ(doc.at(doc.size() - 1).value_or('?'), 'g');
}

TEST("5,000 edits and 2,000 reads") {
    // 50 doublings of "ab", then short edits at the front, which push everything else along.
    Document doc;
    doc.insert(0, "ab");
    for (int i = 0; i < 50; ++i) doc.copy(0, doc.size(), doc.size());
    std::int64_t front = 0;
    for (int i = 0; i < 4949; ++i) {
        if (i % 2) {
            CHECK(doc.copy(front, 2, 0));  // "ab" again
            front += 2;
        } else {
            CHECK(doc.insert(0, "abababababababababab"));
            front += 20;
        }
    }
    std::mt19937_64 rng(37);
    for (int i = 0; i < 2000; ++i) {
        const auto k = static_cast<std::int64_t>(rng() % static_cast<std::uint64_t>(doc.size()));
        CHECK_EQ(doc.at(k).value_or('?'), k % 2 ? 'b' : 'a');
    }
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
