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
        std::size_t handled = 0;
        Derived copy = self();
        for (const Msg& m : messages) {
            switch (m.type) {
                case 'T': copy.on_trade(m); ++handled; break;
                case 'Q': self().on_quote(m); ++handled; break;
                default: break;
            }
        }
        return handled;
    }

    // Default hooks. A derived class hides them by defining its own.
    void on_trade(const Msg&) {}
    void on_quote(const Msg&) {}

private:
    FeedHandler() = default;  // with the friend, only Derived can be built from this base
    friend Derived;

    Derived& self() { return static_cast<Derived&>(*this); }
};
