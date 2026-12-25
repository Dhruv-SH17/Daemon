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
    std::vector<int> sent;
    explicit FakeGateway(std::vector<Reply> r) : replies(std::move(r)) {}
    Reply send(int id) override {
        sent.push_back(id);
        return sent.size() <= replies.size() ? replies[sent.size() - 1] : Reply::accepted;
    }
};

template <class Sender>
void check_sender(auto& expect) {
    using enum Reply;
    FakeGateway a({rejected, accepted});
    expect(Sender(a, 3).submit(7), "keeps trying after a rejection");
    expect(a.sent.size() == 2, "two sends");
}
