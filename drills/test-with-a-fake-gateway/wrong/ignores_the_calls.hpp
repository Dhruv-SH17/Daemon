#pragma once
#include <cstddef>
#include <utility>
#include <vector>

enum class Reply { accepted, busy, rejected };

struct Gateway {
    virtual ~Gateway() = default;
    virtual Reply send(int order_id) = 0;
};

struct FakeGateway : Gateway {
    std::vector<Reply> replies;
    std::size_t at = 0;
    explicit FakeGateway(std::vector<Reply> r) : replies(std::move(r)) {}
    Reply send(int) override { return at < replies.size() ? replies[at++] : Reply::busy; }
};

// Looks only at the return value.
template <class Sender>
void check_sender(auto& expect) {
    using enum Reply;
    FakeGateway a({accepted}), b({busy, busy, accepted}), c({busy, busy, busy}), d({rejected});
    expect(Sender(a, 3).submit(7), "accepted");
    expect(Sender(b, 3).submit(7), "third time lucky");
    expect(!Sender(c, 3).submit(7), "always busy");
    expect(!Sender(d, 3).submit(7), "rejected");
}
