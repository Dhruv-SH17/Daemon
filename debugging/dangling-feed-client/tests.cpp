#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <memory>
#include <optional>
#include <random>

namespace {

using Names = std::vector<std::string>;

std::string quote(int id, int bid, int ask) { return "Q|" + std::to_string(id) + "|" + std::to_string(bid) + "|1|" + std::to_string(ask) + "|1\n"; }

}  // namespace

SAMPLE("the example") {
    FeedClient feed;
    Names seen;
    const Subscription s = feed.quotes().subscribe([&](const Quote& q) { seen.push_back(std::string(q.name) + " " + std::to_string(q.bid)); });
    feed.on_bytes("D|7|MSFT|100\nQ|7|41000|300|41010|500\nQ|7|410");
    CHECK_EQ(feed.pending(), 7);
    CHECK_EQ(seen, (Names{"MSFT 41000"}));
    feed.on_bytes("05|300|41010|500\n");
    CHECK_EQ(seen, (Names{"MSFT 41000", "MSFT 41005"}));
}

SAMPLE("two alerts for the same quote") {
    FeedClient feed;
    int first = 0, second = 0;
    SpreadAlert a(feed, "ABC", 10, [&](const Quote&) { ++first; });
    SpreadAlert b(feed, "ABC", 10, [&](const Quote&) { ++second; });
    feed.on_bytes("D|1|ABC|1\n" + quote(1, 100, 105) + quote(1, 100, 110));
    CHECK_EQ(first, 1);
    CHECK_EQ(second, 1);
    CHECK(a.done() && b.done());
    feed.on_bytes(quote(1, 100, 200));
    CHECK_EQ(first + second, 2);
}

SAMPLE("finding an instrument by name") {
    FeedClient feed;
    feed.on_bytes("D|1|ABC|10\n");
    feed.on_bytes("D|2|XYZ|20\n");
    CHECK(feed.directory().find("ABC") != nullptr);
    CHECK_EQ(feed.directory().find("ABC")->id, 1);
    CHECK_EQ(feed.directory().find("XYZ")->lot, 20);
    CHECK_EQ(std::string(feed.directory().find(1)->name), "ABC");
}

TEST("bad lines are counted, and change nothing else") {
    FeedClient feed;
    feed.on_bytes("\nD\nD|x|A|1\nD|1||1\nD|1|A|0\nD|1|A|1|2\nD|1|A\nZ|1\nQ|1|1|1|1\nQ|1|1|1|1|1x\nT|1|1|\nX|1|1\nQ|1|2|3|4|5|6|7\n");
    CHECK_EQ(feed.stats(), (FeedStats{0, 13, 0}));
    feed.on_bytes("Q|1|1|1|1|1\nT|1|1|1\nX|1\n");
    CHECK_EQ(feed.stats(), (FeedStats{3, 13, 3}));
    CHECK_EQ(feed.directory().size(), 0);
}

TEST("instruments can be changed and removed") {
    FeedClient feed;
    feed.on_bytes("D|1|a-name-that-is-too-long-to-be-stored-inside-a-string|1\n");
    feed.on_bytes("D|2|BBB|1\n");
    feed.on_bytes("D|2|a-name-that-is-too-long-to-be-stored-inside-a-string|1\n");
    CHECK_EQ(feed.stats().malformed, 1);
    feed.on_bytes("D|1|CCC|5\n");
    const Directory& d = feed.directory();
    CHECK(d.find("a-name-that-is-too-long-to-be-stored-inside-a-string") == nullptr);
    CHECK_EQ(d.find("CCC")->lot, 5);
    feed.on_bytes("X|1\n");
    CHECK(d.find("CCC") == nullptr);
    CHECK(d.find(1) == nullptr);
    CHECK_EQ(d.find("BBB")->id, 2);
    CHECK_EQ(d.size(), 1);
}

TEST("any way of cutting up the bytes gives the same events") {
    std::mt19937 rng(5);
    std::string text;
    Names want;
    std::map<int, std::string> names;
    for (int i = 0; i < 400; ++i) {
        const int id = static_cast<int>(rng() % 20);
        const bool define = !names.contains(id) || rng() % 8 == 0;
        if (define) {
            names[id] = "N" + std::to_string(i) + std::string(rng() % 30, 'x');
            text += "D|" + std::to_string(id) + "|" + names[id] + "|1\n";
        }
        text += quote(id, i, i + 1);
        want.push_back(names[id] + " " + std::to_string(i));
    }
    for (int round = 0; round < 30; ++round) {
        FeedClient feed;
        Names got;
        const Subscription s = feed.quotes().subscribe([&](const Quote& q) { got.push_back(std::string(q.name) + " " + std::to_string(q.bid)); });
        for (std::size_t at = 0; at < text.size();) {
            const std::size_t n = 1 + rng() % (round < 10 ? 7 : 500);
            feed.on_bytes(std::string_view(text).substr(at, n));
            at += n;
        }
        CHECK_EQ(got, want);
        for (const auto& [id, name] : names) {
            const Instrument* i = feed.directory().find(name);
            CHECK_MSG(i && i->id == id, "couldn't find " + name + " by its name");
        }
    }
}

TEST("a handler that cancels itself can finish") {
    Hub<int> hub;
    Names seen;
    Subscription a;
    const std::string label = "a label that's too long to be stored inside the string";
    a = hub.subscribe([&, label](int) {
        a.cancel();
        seen.push_back(label);
    });
    const Subscription b = hub.subscribe([&](int) { seen.push_back("b"); });
    hub.publish(1);
    hub.publish(2);
    CHECK_EQ(seen, (Names{label, "b", "b"}));
    CHECK_EQ(hub.size(), 1);
}

TEST("a handler that's cancelled by an earlier one isn't called") {
    Hub<int> hub;
    struct Strategy {
        Strategy(Hub<int>& hub, int& total) : total_(total), subscription_(hub.subscribe([this](int v) { total_ += v * weight_; })) {}
        int& total_;
        int weight_ = 1;
        Subscription subscription_;
    };
    int total = 0, after = 0;
    std::unique_ptr<Strategy> strategy;
    const Subscription first = hub.subscribe([&](int v) {
        if (v == 3) strategy.reset();
    });
    strategy = std::make_unique<Strategy>(hub, total);
    const Subscription last = hub.subscribe([&](int) { ++after; });
    for (int v = 1; v <= 4; ++v) hub.publish(v);
    CHECK_EQ(total, 3);
    CHECK_EQ(after, 4);
}

TEST("a handler that subscribes others") {
    Hub<int> hub;
    std::vector<Subscription> more;
    int calls = 0;
    const std::string label(40, 'x');
    const Subscription first = hub.subscribe([&, label](int v) {
        if (v == 1) {
            for (int i = 0; i < 100; ++i) more.push_back(hub.subscribe([&](int) { ++calls; }));
            CHECK_EQ(label.size(), 40);
            more.pop_back();
        }
    });
    hub.publish(1);
    CHECK_MSG(calls == 0, "new handlers start with the next event");
    CHECK_EQ(hub.size(), 100);
    hub.publish(2);
    CHECK_EQ(calls, 99);
}

TEST("subscriptions can be moved") {
    Hub<int> hub;
    int a = 0, b = 0;
    std::optional<Subscription> old(hub.subscribe([&](int) { ++a; }));
    Subscription kept(std::move(*old));
    old.reset();
    hub.publish(1);
    CHECK_EQ(a, 1);
    kept = hub.subscribe([&](int) { ++b; });
    hub.publish(1);
    CHECK_MSG(a == 1, "assigning to a subscription must cancel the one that it held");
    CHECK_EQ(b, 1);
    CHECK_EQ(hub.size(), 1);
    kept.cancel();
    kept.cancel();
    CHECK(!kept.active());
    CHECK_EQ(hub.size(), 0);
}

TEST("volumes for the whole session") {
    FeedClient feed;
    std::optional<VolumeCounter> counter(feed);
    feed.on_bytes("D|1|ABC|1\nD|2|XYZ|1\n");
    for (int i = 0; i < 50; ++i) feed.on_bytes("T|1|100|2\nT|2|50|3\n");
    CHECK_EQ(counter->volume("ABC"), 100);
    CHECK_EQ(counter->volume("XYZ"), 150);
    CHECK_EQ(counter->volume("NONE"), 0);
    counter.reset();
    CHECK_EQ(feed.trades().size(), 0);
}

TEST("random subscribing and cancelling inside handlers") {
    std::mt19937 rng(11);
    Hub<int> hub;
    std::map<int, Subscription> live;
    std::map<int, int> started;  // the event during which each one subscribed
    int next = 0, now = 0;
    Names problems;
    std::vector<int> called;
    std::function<void()> add = [&] {
        const int id = next++;
        started[id] = now;
        live[id] = hub.subscribe([&, id](int event) {
            if (!live.contains(id)) problems.push_back("called after it was cancelled");
            if (started[id] == event) problems.push_back("called for the event during which it subscribed");
            called.push_back(id);
            if (rng() % 4 == 0) add();
            if (rng() % 4 == 0 && !live.empty()) live.erase(std::next(live.begin(), rng() % live.size()));
        });
    };
    for (now = 1; now <= 2000; ++now) {
        while (live.size() < 5) {
            --now;
            add();
            ++now;
        }
        std::vector<int> expected;
        for (const auto& [id, s] : live) expected.push_back(id);
        called.clear();
        hub.publish(now);
        CHECK(std::is_sorted(called.begin(), called.end()));
        CHECK(std::adjacent_find(called.begin(), called.end()) == called.end());
        for (const int id : expected) {
            if (live.contains(id)) CHECK_MSG(std::binary_search(called.begin(), called.end(), id), "a handler missed an event");
        }
        CHECK_EQ(problems, Names{});
        CHECK_EQ(hub.size(), live.size());
    }
}
