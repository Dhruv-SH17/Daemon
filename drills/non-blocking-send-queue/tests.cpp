#include "solution.hpp"
#include "harness.hpp"
#include <random>

struct Pair {
    int a, b;
    Pair() {
        int s[2];
        CHECK_EQ(::socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0, s), 0);
        a = s[0]; b = s[1];
        int size = 8192;
        ::setsockopt(a, SOL_SOCKET, SO_SNDBUF, &size, sizeof size);
    }
    ~Pair() { ::close(a); ::close(b); }
    std::string read_some(std::size_t max) {
        std::string s(max, '\0');
        const ssize_t n = ::read(b, s.data(), max);
        s.resize(n > 0 ? static_cast<std::size_t>(n) : 0);
        return s;
    }
    std::string read_all() {
        std::string all;
        for (std::string s; !(s = read_some(65536)).empty();) all += s;
        return all;
    }
};
static std::string pattern(std::size_t n) {
    std::string s(n, '\0');
    for (std::size_t i = 0; i < n; ++i) s[i] = static_cast<char>(i * 13 + i / 253);
    return s;
}

SAMPLE("a small message goes straight out") {
    Pair p;
    SendQueue q(p.a);
    CHECK(q.send("hello"));
    CHECK_EQ(q.pending(), 0u);
    CHECK_EQ(p.read_all(), std::string("hello"));
    CHECK(q.flush());
}

SAMPLE("a big message goes out in stages") {
    Pair p;
    SendQueue q(p.a);
    const std::string data = pattern(200'000);
    CHECK(q.send(data));
    CHECK(q.pending() > 0);
    CHECK(q.pending() < data.size());
    std::string got;
    while (q.pending() > 0) {
        got += p.read_all();
        CHECK(q.flush());
    }
    got += p.read_all();
    CHECK(got == data);
}

TEST("later messages wait behind earlier ones") {
    Pair p;
    SendQueue q(p.a);
    const std::string big = pattern(100'000);
    CHECK(q.send(big));
    const std::size_t before = q.pending();
    std::string got = p.read_all();  // there's room again, but old bytes are still waiting
    CHECK(q.send("LAST"));
    CHECK(q.pending() <= before + 4);
    while (q.pending() > 0) {
        CHECK(q.flush());
        got += p.read_all();
    }
    got += p.read_all();
    CHECK(got == big + "LAST");
}

TEST("flushing a full socket returns at once") {
    Pair p;
    SendQueue q(p.a);
    CHECK(q.send(pattern(100'000)));
    const std::size_t before = q.pending();
    for (int i = 0; i < 100; ++i) CHECK(q.flush());
    CHECK_EQ(q.pending(), before);
}

TEST("the caller's buffer can be reused after send") {
    Pair p;
    SendQueue q(p.a);
    std::string data = pattern(50'000);
    const std::string copy = data;
    CHECK(q.send(data));
    std::fill(data.begin(), data.end(), 'X');
    std::string got = p.read_all();
    while (q.pending() > 0) { CHECK(q.flush()); got += p.read_all(); }
    CHECK(got == copy);
}

TEST("a closed peer") {
    Pair p;
    SendQueue q(p.a);
    CHECK(q.send(pattern(100'000)));
    ::close(p.b);
    CHECK(!q.flush());
    SendQueue fresh(p.a);
    CHECK(!fresh.send("x"));
    p.b = -1;
}

TEST("random sends, reads and flushes keep every byte in order") {
    std::mt19937 rng(17);
    Pair p;
    SendQueue q(p.a);
    std::string sent, got;
    for (int i = 0; i < 3000; ++i) {
        switch (rng() % 3) {
        case 0: {
            const std::string m = pattern(rng() % 9000).substr(0) + std::to_string(i);
            CHECK(q.send(m));
            sent += m;
            break;
        }
        case 1: got += p.read_some(1 + rng() % 12000); break;
        default: CHECK(q.flush());
        }
        CHECK(got.size() + q.pending() <= sent.size());
    }
    while (q.pending() > 0) { got += p.read_all(); CHECK(q.flush()); }
    got += p.read_all();
    CHECK_EQ(got.size(), sent.size());
    CHECK(got == sent);
}
