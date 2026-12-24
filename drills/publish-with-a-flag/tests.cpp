#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <thread>

SAMPLE("one message, received once") {
    Mailbox m;
    std::string s = "untouched";
    CHECK(!m.try_receive(s));
    CHECK_EQ(s, std::string("untouched"));
    m.send("BUY 100");
    CHECK(m.try_receive(s));
    CHECK_EQ(s, std::string("BUY 100"));
    CHECK(!m.try_receive(s));
}

TEST("an empty message still counts as a message") {
    Mailbox m;
    std::string s = "old";
    m.send("");
    CHECK(m.try_receive(s));
    CHECK_EQ(s, std::string(""));
    CHECK(!m.try_receive(s));
}

THREAD_TEST("hand-off between two threads") {
    for (int i = 0; i < 300; ++i) {
        auto m = std::make_unique<Mailbox>();
        const std::string sent = "order number " + std::to_string(i) + " with a body too long to store inline";
        std::thread producer([&] { m->send(sent); });
        std::string got;
        while (!m->try_receive(got)) std::this_thread::yield();
        producer.join();
        CHECK_EQ(got, sent);
    }
}
