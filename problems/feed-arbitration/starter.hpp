#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>

enum class Line { a, b };

struct Packet {
    std::uint64_t seq;
    std::uint64_t data;
};

enum class Outcome { delivered, buffered, duplicate, too_far };

// Missing sequence numbers. Both ends are inclusive.
struct Gap {
    std::uint64_t first;
    std::uint64_t last;
    bool confirmed;  // both lines have moved past it
};

class FeedArbiter {
public:
    FeedArbiter(std::uint64_t first_seq, std::size_t window) {
        // TODO
        (void)first_seq;
        (void)window;
    }

    // Calls deliver(const Packet&) for each packet that is now in order.
    template <class Deliver>
    Outcome on_packet(Line line, const Packet& packet, Deliver&& deliver) {
        // TODO
        (void)line;
        (void)packet;
        (void)deliver;
        return Outcome::too_far;
    }

    // Gives up on every missing packet below seq. Returns how many were lost.
    template <class Deliver>
    std::uint64_t declare_lost_before(std::uint64_t seq, Deliver&& deliver) {
        // TODO
        (void)seq;
        (void)deliver;
        return 0;
    }

    // The first missing range, if a later packet is buffered.
    std::optional<Gap> gap() const {
        // TODO
        return std::nullopt;
    }

    std::uint64_t next_seq() const { return 0; }  // TODO
    std::size_t buffered() const { return 0; }    // TODO
};
