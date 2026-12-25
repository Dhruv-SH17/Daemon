#pragma once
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
    explicit VendorAdapter(BookSink& sink) {
        (void)sink;  // TODO
    }
    void on_level(const char* symbol, char side, double price, int size) override {
        (void)symbol, (void)side, (void)price, (void)size;  // TODO
    }
    std::int64_t dropped() const {
        return 0;  // TODO
    }
};
