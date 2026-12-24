#pragma once
#include <cstddef>
#include <span>

struct Msg {
    char type;
    int price;
    int qty;
};

template <class Derived>
class FeedHandler {
public:
    std::size_t process(std::span<const Msg> messages) {
        (void)messages;  // TODO
        return 0;
    }

    // Default hooks: do nothing.
    void on_trade(const Msg&) {}
    void on_quote(const Msg&) {}
};
