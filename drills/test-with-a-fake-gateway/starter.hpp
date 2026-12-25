#pragma once
#include <vector>

enum class Reply { accepted, busy, rejected };

struct Gateway {  // given, don't change it
    virtual ~Gateway() = default;
    virtual Reply send(int order_id) = 0;
};

struct FakeGateway : Gateway {
    Reply send(int order_id) override {
        (void)order_id;  // TODO: record it, and reply as the test asks
        return Reply::accepted;
    }
};

template <class Sender>
void check_sender(auto& expect) {
    FakeGateway gateway;
    Sender sender(gateway, 3);
    expect(sender.submit(7), "an accepted order succeeds");
    // TODO: add checks until every broken version is caught
}
