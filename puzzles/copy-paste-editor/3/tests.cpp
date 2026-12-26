#include "solution.hpp"
#include "harness.hpp"
#include <cstdlib>
#include <limits>
#include <malloc.h>
#include <new>
#include <optional>
#include <random>
#include <string>
#include <vector>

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

std::string read(const Document& doc, std::int64_t version) {
    std::string s;
    for (std::int64_t k = 0; k < doc.size(version); ++k) s += doc.at(version, k).value_or('?');
    return s;
}
}

SAMPLE("the example") {
    Document doc;
    CHECK_EQ(doc.version(), 0);
    CHECK(doc.insert(0, "good"));
    CHECK(doc.insert(0, "very "));
    CHECK_EQ(doc.version(), 2);
    CHECK(doc.go_back(1));
    CHECK_EQ(doc.version(), 1);
    CHECK_EQ(read(doc), "good");
    CHECK(doc.insert(0, "a "));
    CHECK_EQ(doc.version(), 3);
    CHECK(doc.copy_from(2, 0, 5, 2));
    CHECK_EQ(doc.version(), 4);
    CHECK_EQ(read(doc), "a very good");
    CHECK_EQ(doc.at(2, 0).value_or('?'), 'v');
    CHECK_EQ(doc.at(4, 0).value_or('?'), 'a');
    CHECK_EQ(read(doc, 2), "very good");
    CHECK_EQ(read(doc, 3), "a good");
}

SAMPLE("the giant document still works") {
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

TEST("versions that don't exist") {
    Document doc;
    doc.insert(0, "abc");
    for (const std::int64_t bad : {std::int64_t{-1}, std::int64_t{2}, lowest, highest}) {
        CHECK(!doc.go_back(bad));
        CHECK_EQ(doc.size(bad), -1);
        CHECK(!doc.at(bad, 0));
        CHECK(!doc.copy_from(bad, 0, 0, 0));
    }
    CHECK_EQ(doc.version(), 1);
    CHECK_EQ(doc.size(0), 0);
    CHECK(!doc.at(0, 0));
    CHECK(!doc.at(1, 3));
    CHECK(!doc.at(1, -1));
}

TEST("only edits that work make versions") {
    Document doc;
    doc.insert(0, "abc");
    CHECK(!doc.insert(4, "x"));
    CHECK(!doc.copy(2, 2, 0));
    CHECK_EQ(doc.version(), 1);
    CHECK(doc.insert(3, ""));
    CHECK_EQ(doc.version(), 2);
    CHECK(doc.copy(1, 0, 1));
    CHECK_EQ(doc.version(), 3);
    CHECK(doc.go_back(0));
    CHECK(!doc.insert(1, "x"));  // version 0 is empty
    CHECK_EQ(doc.version(), 0);
    CHECK(doc.insert(0, "z"));
    CHECK_EQ(doc.version(), 4);
    CHECK_EQ(read(doc, 3), "abc");
}

TEST("copy_from checks the range in the other version, and the position in this one") {
    Document doc;
    doc.insert(0, "abcdef");
    doc.go_back(0);
    doc.insert(0, "xy");
    CHECK(!doc.copy_from(1, 0, 6, 3));
    CHECK(!doc.copy_from(1, 4, 3, 0));
    CHECK(!doc.copy_from(1, highest, highest, 0));
    CHECK(!doc.copy_from(1, 1, highest, 0));
    CHECK(!doc.copy_from(1, -1, 2, 0));
    CHECK(!doc.copy_from(1, 0, -1, 0));
    CHECK(doc.copy_from(1, 2, 4, 1));
    CHECK_EQ(read(doc), "xcdefy");
    CHECK(doc.copy_from(3, 0, 6, 6));  // this version, as copy does
    CHECK_EQ(read(doc), "xcdefyxcdefy");
}

TEST("two giant documents that share a beginning") {
    Document doc;
    doc.insert(0, "abc");
    for (int i = 0; i < 28; ++i) doc.copy(0, doc.size(), doc.size());
    const std::int64_t split = doc.version();
    doc.insert(0, "L");
    for (int i = 0; i < 28; ++i) doc.copy(0, doc.size(), doc.size());
    const std::int64_t left = doc.version();
    CHECK(doc.go_back(split));
    doc.insert(doc.size(), "R");
    for (int i = 0; i < 28; ++i) doc.copy(0, doc.size(), doc.size());
    const std::int64_t right = doc.version();
    const std::int64_t block = doc.size(split) + 1;
    CHECK_EQ(doc.size(left), doc.size(right));
    CHECK(doc.copy_from(left, 0, doc.size(left), doc.size()));
    std::mt19937_64 rng(41);
    for (int i = 0; i < 2000; ++i) {
        const auto k = static_cast<std::int64_t>(rng() % static_cast<std::uint64_t>(doc.size(left)));
        const std::int64_t in_block = i % 10 ? k % block : (i % 20 ? 0 : block - 1), place = k / block * block + in_block;
        const char l = in_block == 0 ? 'L' : "abc"[(in_block - 1) % 3], r = in_block == block - 1 ? 'R' : "abc"[in_block % 3];
        CHECK_EQ(doc.at(left, place).value_or('?'), l);
        CHECK_EQ(doc.at(right, place).value_or('?'), r);
        CHECK_EQ(doc.at(place).value_or('?'), r);
        CHECK_EQ(doc.at(doc.size(right) + place).value_or('?'), l);
    }
}

TEST("100,000 versions, with many branches and moves") {
    Document doc;
    for (int i = 0; i < 50'000; ++i) doc.insert(doc.size(), i % 2 ? "b" : "a");
    const std::int64_t end = doc.version();
    for (int i = 0; i < 25'000; ++i) {  // branches from the end of a long history
        CHECK(doc.go_back(end));
        CHECK(doc.insert(0, "x"));
        CHECK(doc.copy_from(end, 0, doc.size(end), doc.size()));
    }
    CHECK_EQ(doc.version(), 100'000);
    CHECK_EQ(doc.size(), 100'001);
    std::mt19937 rng(43);
    for (int i = 0; i < 50; ++i) {
        const std::int64_t k = rng() % 50'000, branch = end + 2 * (1 + rng() % 25'000);
        CHECK_EQ(doc.at(branch, 1 + k).value_or('?'), k % 2 ? 'b' : 'a');
        CHECK_EQ(doc.at(branch, 50'001 + k).value_or('?'), k % 2 ? 'b' : 'a');
    }
}

TEST("random versions match a string for each") {
    std::mt19937 rng(47);
    for (int round = 0; round < 40; ++round) {
        Document doc;
        std::vector<std::string> model{""};
        std::size_t current = 0;
        char next = 'a';
        for (int step = 0; step < 60; ++step) {
            const std::string& here = model[current];
            const auto n = static_cast<std::int64_t>(here.size());
            const std::int64_t to = static_cast<std::int64_t>(rng() % (n + 3)) - 1;
            std::string made = here;
            bool fits = to >= 0 && to <= n;
            const auto kind = rng() % 4;
            if (kind == 0) {
                const std::int64_t version = rng() % (model.size() + 1);
                const bool exists = version < static_cast<std::int64_t>(model.size());
                CHECK_EQ(doc.go_back(version), exists);
                if (exists) current = version;
                CHECK_EQ(doc.version(), current);
                continue;
            }
            const std::size_t version = kind == 2 ? current : rng() % model.size();
            const std::string& other = model[version];
            if (kind == 1 || other.empty() || other.size() + here.size() > 400) {
                const std::string text(rng() % 4, next);
                next = next == 'z' ? 'a' : static_cast<char>(next + 1);
                CHECK_EQ(doc.insert(to, text), fits);
                if (fits) made.insert(to, text);
            } else {
                const std::int64_t from = rng() % other.size(), length = rng() % (other.size() - from + 2);
                fits = fits && from + length <= static_cast<std::int64_t>(other.size());
                CHECK_EQ(kind == 2 ? doc.copy(from, length, to) : doc.copy_from(version, from, length, to), fits);
                if (fits) made.insert(to, other.substr(from, length));
            }
            if (fits) {
                model.push_back(made);
                current = model.size() - 1;
            }
            CHECK_EQ(doc.version(), current);
            CHECK_EQ(read(doc), model[current]);
        }
        for (std::size_t v = 0; v < model.size(); ++v) CHECK_EQ(read(doc, v), model[v]);
    }
}
