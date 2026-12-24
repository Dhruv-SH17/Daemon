#pragma once
#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <immintrin.h>

struct Quote {
    std::int64_t bid_price = 0;
    std::int64_t ask_price = 0;
    std::uint32_t bid_size = 0;
    std::uint32_t ask_size = 0;
    std::uint64_t timestamp = 0;
};

class QuoteSeqlock {
    static constexpr std::size_t kWords = sizeof(Quote) / sizeof(std::uint64_t);
    using Words = std::array<std::uint64_t, kWords>;  // bit_cast checks that the sizes match

public:
    void store(const Quote& quote) noexcept {
        const auto words = std::bit_cast<Words>(quote);
        const auto seq = seq_.load(std::memory_order_relaxed);  // only this thread writes seq_
        seq_.store(seq + 1, std::memory_order_relaxed);         // odd: a write is in progress
        // Release on every word: a reader that sees any of them must also see the odd number above.
        for (std::size_t i = 0; i < kWords; ++i) words_[i].store(words[i], std::memory_order_release);
        seq_.store(seq + 2, std::memory_order_release);  // even: a reader that sees this sees every word
    }

    bool try_load(Quote& out) const noexcept {
        const auto before = seq_.load(std::memory_order_acquire);
        // BUG: if a write is in progress for the whole read, both checks see the same odd number
        Words words;
        for (std::size_t i = 0; i < kWords; ++i) words[i] = words_[i].load(std::memory_order_acquire);
        // The acquire loads above keep this one after them.
        if (seq_.load(std::memory_order_relaxed) != before) return false;
        out = std::bit_cast<Quote>(words);
        return true;
    }

    Quote load() const noexcept {
        Quote quote;
        while (!try_load(quote)) _mm_pause();
        return quote;
    }

private:
    alignas(64) std::atomic<std::uint64_t> seq_{0};
    std::array<std::atomic<std::uint64_t>, kWords> words_{};
};
