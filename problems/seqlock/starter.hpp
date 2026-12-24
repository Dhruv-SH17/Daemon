#pragma once
#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>

struct Quote {  // 32 bytes, with no padding
    std::int64_t bid_price = 0;
    std::int64_t ask_price = 0;
    std::uint32_t bid_size = 0;
    std::uint32_t ask_size = 0;
    std::uint64_t timestamp = 0;
};

class QuoteSeqlock {
public:
    // Writer thread only. Never waits.
    void store(const Quote& quote) noexcept {
        // TODO
        (void)quote;
    }

    // Any thread. One attempt: returns false, and leaves out alone, if a store got in the way.
    bool try_load(Quote& out) const noexcept {
        // TODO
        (void)out;
        return false;
    }

    // Any thread. Retries until it has a consistent quote.
    Quote load() const noexcept {
        // TODO
        return {};
    }

private:
    // TODO: a sequence number, and the quote in a form that is free of data races
};
