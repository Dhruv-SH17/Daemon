#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

SAMPLE("a fork shares, and a write separates") {
    CowMemory m(4);
    const int a = m.create();
    CHECK_EQ(a, 1);
    m.write(a, 0, 10);
    CHECK_EQ(m.frames(), 1);
    CHECK_EQ(m.copies(), 0);
    const int b = m.fork(a);
    CHECK_EQ(b, 2);
    CHECK_EQ(m.frames(), 1);
    m.write(b, 0, 20);
    CHECK_EQ(m.frames(), 2);
    CHECK_EQ(m.copies(), 1);
    CHECK_EQ(m.read(a, 0), 10);
    CHECK_EQ(m.read(b, 0), 20);
}

SAMPLE("the last user writes in place") {
    CowMemory m(1);
    const int a = m.create();
    m.write(a, 0, 1);
    const int b = m.fork(a);
    m.write(b, 0, 2);
    m.write(a, 0, 3);
    CHECK_EQ(m.copies(), 1);
    CHECK_EQ(m.frames(), 2);
}

TEST("untouched pages read as zero and cost nothing") {
    CowMemory m(1000);
    const int a = m.create();
    const int b = m.fork(a);
    CHECK_EQ(m.read(b, 999), 0);
    CHECK_EQ(m.frames(), 0);
    m.write(b, 5, 1);
    CHECK_EQ(m.copies(), 0);
    CHECK_EQ(m.read(a, 5), 0);
}

TEST("when the parent exits, the child owns the page") {
    CowMemory m(2);
    const int a = m.create();
    m.write(a, 0, 7);
    m.write(a, 1, 8);
    const int b = m.fork(a);
    m.exit(a);
    CHECK_EQ(m.frames(), 2);
    m.write(b, 0, 9);
    CHECK_EQ(m.copies(), 0);
    CHECK_EQ(m.read(b, 1), 8);
    m.exit(b);
    CHECK_EQ(m.frames(), 0);
}

TEST("a page shared three ways") {
    CowMemory m(1);
    const int a = m.create();
    m.write(a, 0, 5);
    const int b = m.fork(a), c = m.fork(b);
    m.write(a, 0, 6);
    CHECK_EQ(m.copies(), 1);
    m.write(b, 0, 7);
    CHECK_EQ(m.copies(), 2);
    m.write(c, 0, 8);
    CHECK_EQ(m.copies(), 2);
    CHECK_EQ(m.frames(), 3);
    CHECK_EQ(m.read(a, 0) * 100 + m.read(b, 0) * 10 + m.read(c, 0), 678);
}

TEST("random operations against full copies") {
    std::mt19937 rng(5);
    CowMemory m(6);
    std::map<int, std::vector<int>> plain;
    for (int step = 0; step < 20'000; ++step) {
        if (plain.empty()) plain[m.create()] = std::vector<int>(6);
        auto it = std::next(plain.begin(), static_cast<long>(rng() % plain.size()));
        const unsigned op = rng() % 10;
        const int page = static_cast<int>(rng() % 6);
        if (op == 0 && plain.size() < 12) {
            const std::vector<int> copy = it->second;
            const int child = m.fork(it->first);
            CHECK_EQ(plain.count(child), 0u);
            plain[child] = copy;
        } else if (op == 1) {
            m.exit(it->first);
            plain.erase(it);
        } else if (op < 6) {
            m.write(it->first, page, step);
            it->second[static_cast<std::size_t>(page)] = step;
        } else {
            CHECK_EQ(m.read(it->first, page), it->second[static_cast<std::size_t>(page)]);
        }
    }
    while (!plain.empty()) {
        m.exit(plain.begin()->first);
        plain.erase(plain.begin());
    }
    CHECK_EQ(m.frames(), 0);
}
