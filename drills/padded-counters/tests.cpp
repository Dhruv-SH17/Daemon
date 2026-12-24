#include "solution.hpp"
#include "harness.hpp"
#include <latch>
#include <memory>
#include <thread>

SAMPLE("adds up the shards") {
    ShardedCounter<4> c;
    CHECK_EQ(c.total(), 0u);
    c.add(0, 5);
    c.add(3, 2);
    CHECK_EQ(c.total(), 7u);
}

template <std::size_t N> static void check_lines(const ShardedCounter<N>& c) {
    const auto line = [&](std::size_t i) { return reinterpret_cast<std::uintptr_t>(c.address(i)) / 64; };
    const auto begin = reinterpret_cast<std::uintptr_t>(&c), end = begin + sizeof(c);
    CHECK_MSG(begin % 64 == 0 && end % 64 == 0, "the first or last line can be shared with a neighbouring object");
    for (std::size_t i = 0; i < N; ++i) {
        CHECK_MSG(line(i) * 64 >= begin && line(i) * 64 + 64 <= end, "the counts must be stored inside the object");
        for (std::size_t j = 0; j < i; ++j) CHECK_MSG(line(i) != line(j), "two shards share a cache line");
    }
}

TEST("every shard has a line to itself") {
    struct Holder { char before; ShardedCounter<8> c; char after; };
    Holder h{};
    check_lines(h.c);
    auto heap = std::make_unique<Holder>();
    check_lines(heap->c);
    ShardedCounter<1> one;
    check_lines(one);
}

TEST("large counts") {
    ShardedCounter<2> c;
    c.add(0, 5'000'000'000ull);
    c.add(1, 5'000'000'000ull);
    CHECK_EQ(c.total(), 10'000'000'000ull);
}

THREAD_TEST("two writers per shard and a reader lose nothing") {
    for (int round = 0; round < 5; ++round) {
        ShardedCounter<2> c;
        std::latch start(4);  // the writers must overlap, or a lost update may never happen
        std::vector<std::thread> threads;
        for (std::size_t t = 0; t < 4; ++t)
            threads.emplace_back([&, t] {
                start.arrive_and_wait();
                for (int i = 0; i < 100000; ++i) c.add(t % 2, 1);
            });
        std::uint64_t last = 0;
        bool went_down = false;
        for (int i = 0; i < 1000; ++i) {
            const std::uint64_t now = c.total();
            went_down |= now < last;
            last = now;
        }
        for (auto& t : threads) t.join();
        CHECK_MSG(!went_down, "the total went down");
        CHECK_EQ(c.total(), 400000u);
    }
}
