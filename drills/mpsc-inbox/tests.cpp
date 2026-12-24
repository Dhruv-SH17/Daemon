#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <thread>

SAMPLE("drains in order, once") {
    Inbox<std::string> in;
    CHECK(in.drain().empty());
    in.post("new");
    in.post("cancel");
    CHECK_EQ(in.drain(), (std::vector<std::string>{"new", "cancel"}));
    CHECK(in.drain().empty());
}

TEST("can be used again after a drain") {
    Inbox<int> in;
    int next = 0;
    for (int round = 0; round < 50; ++round) {
        std::vector<int> want;
        for (int i = 0; i < round; ++i) { want.push_back(next); in.post(next++); }
        CHECK_EQ(in.drain(), want);
    }
}

TEST("move-only messages, some never drained") {
    Inbox<std::unique_ptr<int>> in;
    in.post(std::make_unique<int>(1));
    auto got = in.drain();
    CHECK_EQ(got.size(), 1);
    CHECK_EQ(*got[0], 1);
    for (int i = 0; i < 5; ++i) in.post(std::make_unique<int>(i));  // freed with the inbox
}

THREAD_TEST("nothing is lost, and each producer's order is kept") {
    constexpr int kThreads = 3, kEach = 20'000;
    Inbox<std::pair<int, int>> in;
    std::vector<std::thread> producers;
    for (int t = 0; t < kThreads; ++t)
        producers.emplace_back([&, t] { for (int i = 0; i < kEach; ++i) in.post({t, i}); });
    int next[kThreads] = {}, total = 0;
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (total < kThreads * kEach) {
        for (auto [t, i] : in.drain()) {
            CHECK_EQ(i, next[t]);
            ++next[t];
            ++total;
        }
        CHECK_MSG(std::chrono::steady_clock::now() < give_up, "messages were lost: only " + std::to_string(total) + " arrived");
    }
    for (auto& p : producers) p.join();
    CHECK(in.drain().empty());
}
