#include "solution.hpp"
#include "harness.hpp"
#include <csignal>
#include <mutex>
#include <shared_mutex>
#include <sys/mman.h>
#include <thread>

// Every field depends on n, so a mixture of two quotes is easy to spot.
static Quote make_quote(std::uint64_t n) {
    return {static_cast<std::int64_t>(n * 3), -static_cast<std::int64_t>(n * 5), static_cast<std::uint32_t>(n * 7),
            static_cast<std::uint32_t>(n * 11), n};
}

static void check_quote(const Quote& q, std::uint64_t n) {
    CHECK_EQ(q.timestamp, n);
    CHECK_EQ(q.bid_price, static_cast<std::int64_t>(n * 3));
    CHECK_EQ(q.ask_price, -static_cast<std::int64_t>(n * 5));
    CHECK_EQ(q.bid_size, static_cast<std::uint32_t>(n * 7));
    CHECK_EQ(q.ask_size, static_cast<std::uint32_t>(n * 11));
}

static void check_not_torn(const Quote& q) {
    const std::uint64_t n = q.timestamp;
    CHECK_MSG(q.bid_price == static_cast<std::int64_t>(n * 3) && q.ask_price == -static_cast<std::int64_t>(n * 5) &&
                  q.bid_size == static_cast<std::uint32_t>(n * 7) && q.ask_size == static_cast<std::uint32_t>(n * 11),
              "torn read: the quote mixes fields from different stores");
}

SAMPLE("load returns the last quote stored") {
    QuoteSeqlock s;
    s.store({10'000, 10'100, 5, 7, 1});
    s.store({10'050, 10'150, 6, 8, 2});
    const Quote q = s.load();
    CHECK_EQ(q.bid_price, 10'050);
    CHECK_EQ(q.ask_price, 10'150);
    CHECK_EQ(q.bid_size, 6);
    CHECK_EQ(q.ask_size, 8);
    CHECK_EQ(q.timestamp, 2);
}

SAMPLE("try_load succeeds when no store is in progress") {
    QuoteSeqlock s;
    s.store(make_quote(3));
    Quote q;
    CHECK(s.try_load(q));
    check_quote(q, 3);
}

TEST("a new seqlock holds a zero quote") {
    QuoteSeqlock s;
    Quote q = make_quote(9);
    CHECK(s.try_load(q));
    check_quote(q, 0);
    check_quote(s.load(), 0);
}

TEST("many stores and loads on one thread") {
    QuoteSeqlock s;
    for (std::uint64_t n = 1; n < 10'000; ++n) {
        s.store(make_quote(n * 0x9E3779B97F4A7C15u));
        Quote q;
        CHECK(s.try_load(q));
        check_quote(q, n * 0x9E3779B97F4A7C15u);
        check_quote(s.load(), n * 0x9E3779B97F4A7C15u);
    }
}

TEST("readers never write to shared memory") {
    constexpr std::size_t kPage = 4096;
    static_assert(sizeof(QuoteSeqlock) <= kPage);
    void* page = ::mmap(nullptr, kPage, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    CHECK(page != MAP_FAILED);
    auto* s = new (page) QuoteSeqlock;
    s->store(make_quote(5));
    std::signal(SIGSEGV, [](int) { jh::fail(0, "a load wrote to the seqlock, or crashed: its memory was read-only"); });
    ::mprotect(page, kPage, PROT_READ);  // from here on, any write to the seqlock faults
    Quote q;
    CHECK(s->try_load(q));
    check_quote(q, 5);
    check_quote(s->load(), 5);
    std::signal(SIGSEGV, SIG_DFL);
    ::munmap(page, kPage);
}

THREAD_TEST("readers never see a torn or older quote") {
    static QuoteSeqlock s;
    constexpr std::uint64_t N = 60'000;
    std::vector<std::thread> readers;
    for (int r = 0; r < 3; ++r)
        readers.emplace_back([] {
            std::uint64_t last = 0;
            Quote q;
            while (last < N) {
                if (!s.try_load(q)) continue;
                check_not_torn(q);
                CHECK_MSG(q.timestamp >= last, "a reader went back to an older quote");
                last = q.timestamp;
            }
        });
    for (std::uint64_t n = 1; n <= N; ++n) {
        s.store(make_quote(n));
        if (n % 16 == 0) std::this_thread::yield();
    }
    for (auto& t : readers) t.join();
    check_quote(s.load(), N);
}

THREAD_TEST("a loaded quote makes the writer's earlier work visible") {
    static QuoteSeqlock s;
    constexpr std::uint64_t N = 20'000;
    static std::uint64_t notes[N + 1];  // not atomic: only the seqlock orders these accesses
    std::vector<std::thread> readers;
    for (int r = 0; r < 3; ++r)
        readers.emplace_back([] {
            std::uint64_t seen = 0;
            while (seen < N) {
                const Quote q = s.load();
                check_not_torn(q);
                seen = q.timestamp;
                CHECK_EQ(notes[seen], seen * 13);
            }
        });
    for (std::uint64_t n = 1; n <= N; ++n) {
        notes[n] = n * 13;
        s.store(make_quote(n));
        if (n % 16 == 0) std::this_thread::yield();
    }
    for (auto& t : readers) t.join();
}

class SharedMutexQuote {
public:
    void store(const Quote& q) { std::unique_lock lock(m_); q_ = q; }
    Quote load() const { std::shared_lock lock(m_); return q_; }
private:
    mutable std::shared_mutex m_;
    Quote q_;
};

template <class S> static double ns_per_load(S& s) {
    constexpr int kReaders = 3, kLoads = 200'000;
    return jh::best_ns(7, [&] {
        std::atomic<int> running{kReaders};
        std::vector<std::thread> readers;
        for (int r = 0; r < kReaders; ++r)
            readers.emplace_back([&] {
                for (int i = 0; i < kLoads; ++i) check_not_torn(s.load());
                running.fetch_sub(1);
            });
        // About one update per microsecond.
        for (std::uint64_t n = 1; running.load() > 0; ++n) {
            s.store(make_quote(n));
            const auto until = std::chrono::steady_clock::now() + std::chrono::microseconds(1);
            while (std::chrono::steady_clock::now() < until) {}
        }
        for (auto& t : readers) t.join();
    }) / kLoads;
}

PERF_TEST("3 readers and a writer, against std::shared_mutex") {
    static QuoteSeqlock s;
    static SharedMutexQuote baseline;
    const double ours = ns_per_load(s), theirs = ns_per_load(baseline);
    jh::metric("per load", ours, "ns");
    jh::metric("per load with shared_mutex", theirs, "ns");
    CHECK_MSG(ours * 2 < theirs, "loads are less than twice as fast as with a shared_mutex");
}
