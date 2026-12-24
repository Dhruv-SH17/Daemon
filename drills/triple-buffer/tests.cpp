#include "solution.hpp"
#include "harness.hpp"
#include <thread>

SAMPLE("reads the latest value once") {
    TripleBuffer<int> latest;
    int x = 77;
    CHECK(!latest.read(x));
    CHECK_EQ(x, 77);
    latest.write(1);
    latest.write(2);
    CHECK(latest.read(x));
    CHECK_EQ(x, 2);
    x = 77;
    CHECK(!latest.read(x));
    CHECK_EQ(x, 77);
}

TEST("any pattern of writes and reads") {
    TripleBuffer<std::string> latest;
    std::string x;
    int n = 0;
    for (int round = 0; round < 200; ++round) {
        const int writes = round % 5;
        for (int i = 0; i < writes; ++i) latest.write("a value too long to be stored inline " + std::to_string(++n));
        CHECK_EQ(latest.read(x), writes > 0);
        if (writes) CHECK_EQ(x, "a value too long to be stored inline " + std::to_string(n));
        CHECK(!latest.read(x));
    }
}

struct Quote {
    long seq = 0;
    long copies[15] = {};
};

THREAD_TEST("never torn, never older, and the last value arrives") {
    static TripleBuffer<Quote> latest;
    constexpr long kLast = 30'000;
    std::thread writer([] {
        Quote q;
        for (long i = 1; i <= kLast; ++i) {
            q.seq = i;
            for (long& c : q.copies) c = i;
            latest.write(q);
        }
    });
    Quote q;
    long seen = 0;
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (seen < kLast) {
        if (!latest.read(q)) {
            CHECK_MSG(std::chrono::steady_clock::now() < give_up, "the last value never arrived");
            std::this_thread::yield();
            continue;
        }
        CHECK_MSG(q.seq > seen, "read returned a value that was already read, or an older one");
        for (long c : q.copies) CHECK_MSG(c == q.seq, "the value was torn");
        seen = q.seq;
    }
    writer.join();
}
