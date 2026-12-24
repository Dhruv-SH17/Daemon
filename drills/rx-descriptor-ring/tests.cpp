#include "solution.hpp"
#include "harness.hpp"
#include <deque>
#include <random>

static bool rx(RxRing& r, const std::string& s) { return r.card_receive(std::as_bytes(std::span(s))); }
static std::string poll(RxRing& r, std::size_t budget) {
    std::string out;
    const std::size_t n = r.poll(budget, [&](std::span<const std::byte> f) {
        out.append(reinterpret_cast<const char*>(f.data()), f.size());
        out += ' ';
    });
    CHECK_EQ(n, static_cast<std::size_t>(std::count(out.begin(), out.end(), ' ')));
    return out;
}
using S = std::string;

SAMPLE("the example") {
    RxRing r(4, 2);
    for (const char* s : {"a", "b", "c", "d"}) CHECK(rx(r, s));
    CHECK(!rx(r, "e"));
    CHECK_EQ(poll(r, 1), S("a "));
    CHECK_EQ(r.doorbells(), 0u);
    CHECK(!rx(r, "f"));
    CHECK_EQ(poll(r, 1), S("b "));
    CHECK_EQ(r.doorbells(), 1u);
    CHECK(rx(r, "g"));
    CHECK(rx(r, "h"));
    CHECK(!rx(r, "i"));
    CHECK_EQ(r.dropped(), 3u);
    CHECK_EQ(poll(r, 100), S("c d g h "));
    CHECK_EQ(r.doorbells(), 2u);
}

SAMPLE("an empty ring") {
    RxRing r(8, 1);
    CHECK_EQ(poll(r, 10), S(""));
    CHECK_EQ(r.doorbells(), 0u);
    CHECK_EQ(r.dropped(), 0u);
}

TEST("a frame is handled once") {
    RxRing r(2, 1);
    CHECK(rx(r, "x"));
    CHECK_EQ(poll(r, 10), S("x "));
    CHECK_EQ(poll(r, 10), S(""));
    CHECK_EQ(r.doorbells(), 1u);
}

TEST("frame sizes") {
    RxRing r(4, 1);
    CHECK(rx(r, S(RxRing::buffer_size, 'm')));
    CHECK(!rx(r, S(RxRing::buffer_size + 1, 'n')));
    CHECK(rx(r, ""));
    CHECK(rx(r, "end"));
    CHECK_EQ(r.dropped(), 1u);
    CHECK_EQ(poll(r, 10), S(RxRing::buffer_size, 'm') + "  end ");
}

TEST("one doorbell covers a whole poll") {
    RxRing r(64, 16);
    for (int i = 0; i < 64; ++i) CHECK(rx(r, "z"));
    r.poll(15, [](auto) {});
    CHECK_EQ(r.doorbells(), 0u);
    r.poll(40, [](auto) {});
    CHECK_EQ(r.doorbells(), 1u);
    r.poll(9, [](auto) {});
    CHECK_EQ(r.doorbells(), 1u);
    for (int i = 0; i < 55; ++i) CHECK(rx(r, "z"));
    CHECK_MSG(!rx(r, "z"), "9 descriptors haven't been given back yet");
}

TEST("a batch as large as the ring") {
    RxRing r(4, 4);
    for (int round = 0; round < 10; ++round) {
        for (int i = 0; i < 4; ++i) CHECK(rx(r, "q"));
        CHECK(!rx(r, "q"));
        CHECK_EQ(poll(r, 4), S("q q q q "));
    }
    CHECK_EQ(r.doorbells(), 10u);
    CHECK_EQ(r.dropped(), 10u);
}

TEST("random traffic matches a simple model") {
    std::mt19937 rng(8);
    for (int round = 0; round < 40; ++round) {
        const std::size_t size = std::size_t{1} << rng() % 6, batch = 1 + rng() % size;
        RxRing r(size, batch);
        std::deque<S> queue;
        std::size_t owned = size, held = 0, dropped = 0, bells = 0;
        for (int i = 0; i < 1000; ++i) {
            if (rng() % 5 < 3) {
                const S f = std::to_string(i);
                const bool ok = owned > 0;
                CHECK_EQ(rx(r, f), ok);
                if (ok) { queue.push_back(f); --owned; } else ++dropped;
            } else {
                const std::size_t budget = rng() % (size + 2);
                S expected;
                for (std::size_t k = 0; k < budget && !queue.empty(); ++k) {
                    expected += queue.front() + " ";
                    queue.pop_front();
                    ++held;
                }
                if (held >= batch) { owned += held; held = 0; ++bells; }
                CHECK_EQ(poll(r, budget), expected);
            }
            CHECK_EQ(r.dropped(), dropped);
            CHECK_EQ(r.doorbells(), bells);
        }
    }
}
