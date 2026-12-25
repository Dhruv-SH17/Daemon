#pragma once
#include <cstddef>
#include <utility>
#include <vector>

enum class Reply { accepted, busy, rejected };

struct Gateway {  // given, don't change it
    virtual ~Gateway() = default;
    virtual Reply send(int order_id) = 0;
};

// Plays back a list of replies, then accepts everything, and remembers what it was sent.
struct FakeGateway : Gateway {
    std::vector<Reply> replies;
    std::vector<int> sent;

    explicit FakeGateway(std::vector<Reply> r) : replies(std::move(r)) {}
    Reply send(int order_id) override {
        const std::size_t i = sent.size();
        sent.push_back(order_id);
        return i < replies.size() ? replies[i] : Reply::accepted;
    }
};

template <class Sender>
void check_sender(auto& expect) {
    using enum Reply;
    using Ids = std::vector<int>;
    {
        FakeGateway gateway({accepted});
        expect(Sender(gateway, 3).submit(7), "an accepted order succeeds");
        expect(gateway.sent == Ids{7}, "it's sent once");
    }
    {
        FakeGateway gateway({busy, busy, accepted});
        expect(Sender(gateway, 3).submit(7), "the last attempt can succeed");
        expect(gateway.sent == Ids{7, 7, 7}, "each attempt sends the same id");
    }
    {
        FakeGateway gateway({busy, busy, busy});
        expect(!Sender(gateway, 3).submit(7), "always busy fails");
        expect(gateway.sent == Ids{7, 7, 7}, "it stops at the limit");
    }
    {
        FakeGateway gateway({rejected});
        expect(!Sender(gateway, 3).submit(7), "a rejected order fails");
        expect(gateway.sent == Ids{7}, "a rejection isn't retried");
    }
    {
        FakeGateway gateway({busy, rejected});
        expect(!Sender(gateway, 3).submit(7), "busy, then rejected, fails");
        expect(gateway.sent == Ids{7, 7}, "it stops at the rejection");
    }
    {
        FakeGateway gateway({busy});
        expect(!Sender(gateway, 1).submit(7), "one attempt means no retry");
        expect(gateway.sent == Ids{7}, "one attempt sends once");
    }
    {
        FakeGateway gateway({busy, busy, busy, busy, busy, accepted});
        Sender sender(gateway, 3);
        expect(!sender.submit(7), "the first order runs out of attempts");
        expect(sender.submit(8), "the second order has all its attempts");
        expect(gateway.sent == Ids{7, 7, 7, 8, 8, 8}, "attempts are counted for each order");
    }
}
