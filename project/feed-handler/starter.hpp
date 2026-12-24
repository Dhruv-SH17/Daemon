#pragma once
#include "types.hpp"
#include <cstddef>
#include <cstdint>
#include <span>

struct FeedStats {
    std::uint64_t delivered = 0;   // packets passed on
    std::uint64_t duplicates = 0;  // packets already delivered, given up on or held
    std::uint64_t too_far = 0;     // packets so far ahead that we skipped to them
    std::uint64_t malformed = 0;
    std::uint64_t lost = 0;        // sequence numbers given up on
};

template <class Handler>
class FeedHandler {
public:
    static constexpr std::size_t kWindow = 256;

    explicit FeedHandler(Handler& handler) : handler_(handler) {}

    // A packet from either line. Its bytes are only valid during the call.
    void on_packet(std::span<const std::byte> packet) {
        // TODO
        (void)packet;
    }

    // Stop waiting for the missing packets before the first one that's held.
    void give_up() {
        // TODO
    }

    // Is any packet held?
    bool waiting() const {
        // TODO
        return false;
    }

    std::uint64_t next_seq() const {
        // TODO
        return 1;
    }

    const FeedStats& stats() const { return stats_; }

private:
    Handler& handler_;
    FeedStats stats_;
    // TODO: somewhere to hold packets
};
