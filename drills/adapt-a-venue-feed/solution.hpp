#pragma once
#include <cmath>
#include <cstdint>
#include <string_view>

struct VendorListener {  // from the vendor's header
    virtual ~VendorListener() = default;
    virtual void on_level(const char* symbol, char side, double price, int size) = 0;
};

enum class Side { bid, ask };
struct BookSink {  // yours
    virtual ~BookSink() = default;
    virtual void set(std::string_view symbol, Side side, std::int64_t cents, std::int64_t size) = 0;
    virtual void remove(std::string_view symbol, Side side, std::int64_t cents) = 0;
};

class VendorAdapter : public VendorListener {
public:
    explicit VendorAdapter(BookSink& sink) : sink_(sink) {}

    void on_level(const char* symbol, char side, double price, int size) override {
        const bool bid = side == 'B', ask = side == 'S' || side == 's';
        if (!symbol || !*symbol || !(bid || ask) || size < 0) {
            ++dropped_;
            return;
        }
        const Side s = bid ? Side::bid : Side::ask;
        const std::int64_t cents = std::llround(price * 100);  // nearest, not towards zero
        if (size == 0) sink_.remove(symbol, s, cents);
        else sink_.set(symbol, s, cents, size);
    }

    std::int64_t dropped() const { return dropped_; }

private:
    BookSink& sink_;
    std::int64_t dropped_ = 0;
};
