#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <random>
#include <string>
#include <utility>
#include <vector>

static const std::string kLong(100, 'L');

// Checks contents, size and terminator.
#define CHECK_STR(s, expected)                                      \
    do {                                                            \
        CHECK_EQ((s).size(), std::string_view(expected).size());    \
        CHECK_EQ((s).view(), std::string_view(expected));           \
        CHECK_EQ(static_cast<int>((s).c_str()[(s).size()]), 0);     \
    } while (0)

SAMPLE("short strings live inside the object") {
    const auto before = jh::alloc_count();
    SmallString symbol("AAPL");
    symbol.append(".OQ");
    CHECK_STR(symbol, "AAPL.OQ");
    CHECK_EQ(jh::alloc_count() - before, 0);
}

SAMPLE("copies are independent") {
    SmallString a("AAPL.OQ");
    SmallString b(a);
    CHECK_STR(b, "AAPL.OQ");
    b[0] = 'X';
    CHECK_STR(a, "AAPL.OQ");
    CHECK_STR(b, "XAPL.OQ");
}

SAMPLE("a moved-from string is empty") {
    SmallString a("AAPL.OQ");
    SmallString b(std::move(a));
    CHECK_STR(b, "AAPL.OQ");
    CHECK(a.empty());
    CHECK_STR(a, "");
}

TEST("size, capacity and every length up to 40") {
    CHECK_MSG(sizeof(SmallString) <= 32, "sizeof(SmallString) is " + std::to_string(sizeof(SmallString)) + " (limit 32)");
    SmallString empty;
    CHECK_STR(empty, "");
    CHECK(empty.empty());
    CHECK(empty.capacity() >= 15);

    const auto before = jh::alloc_count();
    SmallString s;
    for (int i = 0; i < 15; ++i) s.push_back(static_cast<char>('a' + i));
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_STR(s, "abcdefghijklmno");
    s.push_back('p');
    CHECK_STR(s, "abcdefghijklmnop");
    for (std::size_t n = 0; n <= 40; ++n) {
        const std::string t(n, 'q');
        SmallString u{std::string_view(t)};
        CHECK_STR(u, t);
        CHECK(u.capacity() >= u.size());
        CHECK(u.capacity() >= 15);
        SmallString v(u);
        CHECK_STR(v, t);
        SmallString w(std::move(u));
        CHECK_STR(w, t);
        CHECK_STR(u, "");
    }
}

TEST("copying, moving and assigning short strings never allocates") {
    SmallString a("abcdefghijklmno"), b("x"), c;
    const auto before = jh::alloc_count();
    SmallString d(a);
    b = a;
    c = std::move(b);
    SmallString e(std::move(c));
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_STR(d, "abcdefghijklmno");
    CHECK_STR(e, "abcdefghijklmno");
    CHECK_STR(b, "");
    CHECK_STR(c, "");
}

TEST("moving a long string takes over its buffer") {
    CHECK(std::is_nothrow_move_constructible_v<SmallString>);
    CHECK(std::is_nothrow_move_assignable_v<SmallString>);
    SmallString a{std::string_view(kLong)};
    CHECK_STR(a, kLong);
    const char* p = a.c_str();
    const auto before = jh::alloc_count();
    SmallString b(std::move(a));
    CHECK_MSG(b.c_str() == p, "the move constructor didn't take over the heap buffer");
    CHECK_STR(b, kLong);
    CHECK_STR(a, "");
    SmallString c("short");
    c = std::move(b);
    CHECK_MSG(c.c_str() == p, "move assignment didn't take over the heap buffer");
    CHECK_STR(c, kLong);
    CHECK_STR(b, "");
    CHECK_EQ(jh::alloc_count() - before, 0);
    a.append("again");
    b.push_back('z');
    CHECK_STR(a, "again");
    CHECK_STR(b, "z");
}

TEST("assignment between every pair of sizes") {
    const std::string values[] = {"", "short", std::string(15, 'f'), std::string(16, 's'), kLong, std::string(500, 'h')};
    for (const auto& x : values)
        for (const auto& y : values) {
            const SmallString from{std::string_view(y)};
            SmallString copied{std::string_view(x)}, moved{std::string_view(x)}, source{std::string_view(y)};
            const bool fits = y.size() <= copied.capacity();
            const auto before = jh::alloc_count();
            copied = from;
            if (fits) CHECK_EQ(jh::alloc_count() - before, 0);
            const auto before_move = jh::alloc_count();
            moved = std::move(source);
            CHECK_EQ(jh::alloc_count() - before_move, 0);
            CHECK_STR(copied, y);
            CHECK_STR(from, y);
            CHECK_STR(moved, y);
            CHECK_STR(source, "");
            copied.append("!");
            CHECK_STR(from, y);
        }
}

TEST("self-assignment by copy and by move") {
    for (const std::string& t : {std::string("short"), kLong}) {
        SmallString s{std::string_view(t)};
        SmallString& self = s;
        s = self;
        CHECK_STR(s, t);
        s = std::move(self);
        CHECK_STR(s, t);
    }
}

TEST("append from the string itself") {
    SmallString s("abc");
    std::string expected = "abc";
    for (int i = 0; i < 10; ++i) {
        s.append(s.view());
        expected += std::string(expected);
        CHECK_STR(s, expected);
    }
    // Append a part of the string at the moment it outgrows its buffer: first the inline one, then the heap one.
    SmallString t("0123456789abcde");
    std::string u = "0123456789abcde";
    CHECK_STR(t, u);
    for (int i = 0; i < 3; ++i) {
        while (t.size() < t.capacity()) {
            t.push_back('+');
            u += '+';
        }
        t.append(t.view().substr(5, 8));
        u += u.substr(5, 8);
        CHECK_STR(t, u);
    }
}

TEST("embedded nulls and null views") {
    const std::string_view raw("a\0b\0c", 5);
    SmallString s(raw);
    CHECK_STR(s, raw);
    s.append(raw);
    CHECK_EQ(s.size(), 10);
    CHECK_EQ(s.view().substr(5), raw);
    CHECK(!(s == SmallString("a")));
    SmallString n{std::string_view{}};
    CHECK_STR(n, "");
    n.append(std::string_view{});
    CHECK_STR(n, "");
    CHECK(n == SmallString());
}

TEST("clear keeps the capacity") {
    SmallString s{std::string_view(kLong)};
    CHECK_EQ(s.size(), 100);
    const auto cap = s.capacity();
    s.clear();
    CHECK_STR(s, "");
    CHECK_EQ(s.capacity(), cap);
    const auto before = jh::alloc_count();
    s.append(kLong);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_STR(s, kLong);
}

TEST("growth is amortised") {
    SmallString s;
    const auto before = jh::alloc_count();
    for (int i = 0; i < 100'000; ++i) s.push_back('x');
    const auto allocs = jh::alloc_count() - before;
    CHECK_EQ(s.size(), 100'000);
    CHECK_MSG(allocs <= 40, "100,000 push_backs made " + std::to_string(allocs) + " allocations (limit 40)");
}

TEST("strings survive a std::vector reallocating") {
    std::vector<SmallString> v;
    for (int i = 0; i < 500; ++i) {
        v.emplace_back(std::string_view(std::to_string(i)));
        v.emplace_back(std::string_view(kLong + std::to_string(i)));
    }
    for (std::size_t i = 0; i < 500; ++i) {
        const std::string number = std::to_string(i), longer = kLong + number;
        CHECK_STR(v[2 * i], number);
        CHECK_STR(v[2 * i + 1], longer);
    }
}

TEST("random operations match std::string") {
    std::mt19937 rng(12345);
    std::vector<SmallString> s(4);
    std::vector<std::string> ref(4);
    for (int step = 0; step < 30'000; ++step) {
        const std::size_t i = rng() % 4, j = rng() % 4;
        switch (rng() % 7) {
            case 0:
                s[i].push_back('p');
                ref[i] += 'p';
                break;
            case 1: {
                const std::string t(rng() % 24, static_cast<char>('a' + rng() % 26));
                s[i].append(t);
                ref[i] += t;
                break;
            }
            case 2:
                s[i] = s[j];
                if (i != j) ref[i] = ref[j];
                break;
            case 3:
                if (i != j) {
                    s[i] = std::move(s[j]);
                    ref[i] = ref[j];
                    ref[j].clear();
                }
                break;
            case 4:
                s[i].clear();
                ref[i].clear();
                break;
            case 5:
                if (ref[i].size() < 200) {
                    s[i].append(s[i].view());
                    ref[i] += std::string(ref[i]);
                }
                break;
            case 6:
                if (!ref[i].empty()) {
                    const std::size_t k = rng() % ref[i].size();
                    CHECK_EQ(s[i].size(), ref[i].size());
                    s[i][k] = '#';
                    ref[i][k] = '#';
                }
                break;
        }
        CHECK_STR(s[i], ref[i]);
        CHECK_STR(s[j], ref[j]);
        CHECK_EQ(s[i] == s[j], ref[i] == ref[j]);
    }
}
