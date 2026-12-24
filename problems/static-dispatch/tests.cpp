#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <random>
#include <string>
#include <vector>

struct CountAdds {
    int adds = 0;
    void on(const AddOrder&) { ++adds; }
    void on(const CancelOrder&) {}
};

// Handles everything, and can't be copied or moved.
struct Recorder {
    std::vector<std::string> log;
    Recorder() = default;
    Recorder(const Recorder&) = delete;
    Recorder& operator=(const Recorder&) = delete;
    void on(const AddOrder& m) { log.push_back("add " + std::to_string(m.id) + " " + std::to_string(m.price)); }
    void on(const CancelOrder& m) { log.push_back("cancel " + std::to_string(m.id)); }
    void on(const Trade& m) { log.push_back("trade " + std::to_string(m.id)); }
    void on(const Heartbeat& m) { log.push_back("heartbeat " + std::to_string(m.time_ns)); }
    void on_batch_end() { log.push_back("end"); }
};

template <class H> constexpr bool can_dispatch = requires { typename FeedDispatcher<H>; };

SAMPLE("calls the handler, and reports a type it doesn't handle") {
    CountAdds h;
    FeedDispatcher d(h);
    CHECK_EQ(d.dispatch(AddOrder{1, 100, 10, 'B'}), true);
    CHECK_EQ(h.adds, 1);
    CHECK_EQ(d.dispatch(Trade{1, 100, 5}), false);
    CHECK_EQ(d.dispatch(CancelOrder{1, 5}), true);
    CHECK_EQ(h.adds, 1);
}

SAMPLE("the concept rejects a type that isn't a handler") {
    CHECK_EQ(FeedHandler<int>, false);
    CHECK_EQ(FeedHandler<CountAdds>, true);
}

SAMPLE("a batch runs in order, then on_batch_end is called") {
    Recorder h;
    FeedDispatcher d(h);
    const std::vector<Message> batch{AddOrder{7, -5, 1, 'S'}, Trade{7, -5, 1}, Heartbeat{99}, CancelOrder{8, 1}};
    CHECK_EQ(d.dispatch_batch(batch), 4);
    CHECK_EQ(h.log, (std::vector<std::string>{"add 7 -5", "trade 7", "heartbeat 99", "cancel 8", "end"}));
}

struct OnlyAdd { void on(const AddOrder&) {} };
struct OnlyCancel { void on(const CancelOrder&) {} };
struct NoAdd { void on(const CancelOrder&) {} void on(const Trade&) {} void on(const Heartbeat&) {} };
struct MutableAdd { void on(AddOrder&) {} void on(const CancelOrder&) {} };
struct ByValue { void on(AddOrder) {} void on(CancelOrder) {} };
struct Generic { int n = 0; template <class M> void on(const M&) { ++n; } };
class PrivateOn { void on(const AddOrder&); void on(const CancelOrder&); };
struct ConstOnly { void on(const AddOrder&) const {} void on(const CancelOrder&) const {} };

TEST("both mandatory functions are required") {
    CHECK_MSG((!FeedHandler<OnlyAdd>), "a handler without on(const CancelOrder&) was accepted");
    CHECK_MSG((!FeedHandler<OnlyCancel>), "a handler without on(const AddOrder&) was accepted");
    CHECK_MSG((!FeedHandler<NoAdd>), "a handler without on(const AddOrder&) was accepted");
    CHECK_MSG((!FeedHandler<PrivateOn>), "a handler whose on() is private was accepted");
    CHECK_MSG((!FeedHandler<MutableAdd>), "a handler with on(AddOrder&) can't take a const message, but was accepted");
}

TEST("any callable form of on() is accepted") {
    CHECK_MSG((FeedHandler<ByValue>), "on(AddOrder) by value was rejected");
    CHECK_MSG((FeedHandler<Generic>), "a template on() was rejected");
    CHECK_MSG((FeedHandler<ConstOnly>), "a const on() was rejected");
    CHECK_MSG((FeedHandler<const ConstOnly>), "a const handler with const on() was rejected");
    CHECK_MSG((!FeedHandler<const CountAdds>), "a const handler with a non-const on() was accepted");
}

TEST("the dispatcher is constrained") {
    CHECK_EQ(can_dispatch<CountAdds>, true);
    CHECK_EQ(can_dispatch<OnlyAdd>, false);
    CHECK_EQ(can_dispatch<int>, false);
}

struct MutableTrade {
    int trades = 0;
    void on(const AddOrder&) {}
    void on(const CancelOrder&) {}
    void on(Trade&) { ++trades; }
};

TEST("handles<M> reports what the handler accepts") {
    CHECK_EQ(FeedDispatcher<CountAdds>::handles<AddOrder>, true);
    CHECK_EQ(FeedDispatcher<CountAdds>::handles<CancelOrder>, true);
    CHECK_EQ(FeedDispatcher<CountAdds>::handles<Trade>, false);
    CHECK_EQ(FeedDispatcher<CountAdds>::handles<Heartbeat>, false);
    CHECK_EQ(FeedDispatcher<Recorder>::handles<Heartbeat>, true);
    CHECK_EQ(FeedDispatcher<Generic>::handles<Trade>, true);
    CHECK_EQ(FeedDispatcher<MutableTrade>::handles<Trade>, false);
}

TEST("on(Trade&) doesn't count as handling a const Trade") {
    MutableTrade h;
    FeedDispatcher d(h);
    CHECK_EQ(d.dispatch(Trade{1, 2, 3}), false);
    CHECK_EQ(h.trades, 0);
}

struct ReturnsFalse {
    int calls = 0;
    bool on(const AddOrder&) { ++calls; return false; }
    int on(const CancelOrder&) { ++calls; return 0; }
    std::string on(const Trade&) { ++calls; return ""; }
};

TEST("the value returned by on() is ignored") {
    ReturnsFalse h;
    FeedDispatcher d(h);
    CHECK_EQ(d.dispatch(AddOrder{}), true);
    CHECK_EQ(d.dispatch(CancelOrder{}), true);
    CHECK_EQ(d.dispatch(Trade{}), true);
    CHECK_EQ(d.dispatch(Heartbeat{}), false);
    CHECK_EQ(h.calls, 3);
}

struct BatchCounter {
    int ends = 0, seen = 0, seen_at_end = -1;
    void on(const AddOrder&) { ++seen; }
    void on(const CancelOrder&) { ++seen; }
    void on_batch_end() { ++ends; seen_at_end = seen; }
};

TEST("on_batch_end runs once per batch, even an empty one") {
    BatchCounter h;
    FeedDispatcher d(h);
    CHECK_EQ(d.dispatch_batch(std::span<const Message>{}), 0);
    CHECK_EQ(h.ends, 1);
    const std::vector<Message> batch{AddOrder{}, Trade{}, CancelOrder{}, Heartbeat{}};
    CHECK_EQ(d.dispatch_batch(batch), 2);
    CHECK_EQ(h.ends, 2);
    CHECK_EQ(h.seen_at_end, 2);
    d.dispatch(AddOrder{});
    CHECK_EQ(h.ends, 2);
}

TEST("on_batch_end is optional") {
    CountAdds h;
    FeedDispatcher d(h);
    const std::vector<Message> batch{Heartbeat{}, AddOrder{}, AddOrder{}, Trade{}};
    CHECK_EQ(d.dispatch_batch(batch), 2);
    CHECK_EQ(h.adds, 2);
}

TEST("a const handler works") {
    const ConstOnly h;
    FeedDispatcher<const ConstOnly> d(h);
    CHECK_EQ(d.dispatch(AddOrder{}), true);
    CHECK_EQ(d.dispatch(Trade{}), false);
}

TEST("dispatching never allocates") {
    Generic h;
    FeedDispatcher d(h);
    const std::vector<Message> batch(1000, Message{Trade{1, 2, 3}});
    const auto before = jh::alloc_count();
    CHECK_EQ(d.dispatch_batch(batch), 1000);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(h.n, 1000);
}

struct VirtualHandler {
    virtual void on(const AddOrder&) = 0;
    virtual void on(const CancelOrder&) = 0;
    virtual void on(const Trade&) {}
    virtual void on(const Heartbeat&) {}
    virtual ~VirtualHandler() = default;
};
struct VirtualVolume final : VirtualHandler {
    using VirtualHandler::on;
    std::uint64_t volume = 0;
    void on(const AddOrder& m) override { volume += m.qty; }
    void on(const CancelOrder& m) override { volume -= m.qty; }
};
struct StaticVolume {
    std::uint64_t volume = 0;
    void on(const AddOrder& m) { volume += m.qty; }
    void on(const CancelOrder& m) { volume -= m.qty; }
};

PERF_TEST("compared with the virtual interface") {
    std::mt19937 rng(1);
    std::vector<Message> batch;
    for (int i = 0; i < 100'000; ++i) {
        switch (rng() % 4) {
            case 0: batch.push_back(AddOrder{1, 2, 3, 'B'}); break;
            case 1: batch.push_back(CancelOrder{1, 1}); break;
            case 2: batch.push_back(Trade{1, 2, 3}); break;
            default: batch.push_back(Heartbeat{1});
        }
    }
    auto owned = std::make_unique<VirtualVolume>();
    VirtualHandler* volatile hidden = owned.get();  // stops the compiler seeing the dynamic type
    const double with_virtual = jh::best_ns(30, [&] {
        VirtualHandler* h = hidden;
        for (const Message& m : batch) std::visit([h](const auto& x) { h->on(x); }, m);
        jh::clobber();
    });
    StaticVolume h;
    FeedDispatcher d(h);
    const double with_static = jh::best_ns(30, [&] {
        jh::do_not_optimize(d.dispatch_batch(batch));
        jh::do_not_optimize(h.volume);
    });
    CHECK_EQ(h.volume, owned->volume);
    const double n = static_cast<double>(batch.size());
    jh::metric("static", with_static / n, "ns/message");
    jh::metric("virtual", with_virtual / n, "ns/message");
    CHECK_MSG(with_static < with_virtual * 2, "static dispatch took over twice as long as the virtual version");
}
