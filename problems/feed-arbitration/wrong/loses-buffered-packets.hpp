#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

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
    FeedArbiter(std::uint64_t first_seq, std::size_t window) : next_(first_seq), slots_(window) {}

    template <class Deliver>
    Outcome on_packet(Line line, const Packet& packet, Deliver&& deliver) {
        std::uint64_t& highest = highest_[line == Line::a ? 0 : 1];
        highest = std::max(highest, packet.seq);

        if (packet.seq < next_) return Outcome::duplicate;
        if (packet.seq - next_ >= slots_.size()) return Outcome::too_far;  // next_ + window could overflow
        Slot& s = slot(packet.seq);
        if (s.full) return Outcome::duplicate;
        if (packet.seq != next_) {
            s = {packet, true};
            ++buffered_;
            return Outcome::buffered;
        }
        deliver(packet);
        ++next_;
        deliver_run(deliver);
        return Outcome::delivered;
    }

    template <class Deliver>
    std::uint64_t declare_lost_before(std::uint64_t seq, Deliver&& deliver) {
        std::uint64_t lost = 0;
        // Buffered packets are all within one window, so this loop is bounded by the window, not by seq.
        while (next_ < seq && buffered_ > 0) {
            if (slot(next_).full) {
                slot(next_).full = false;
                --buffered_;
                ++lost;
                ++next_;
            } else {
                ++lost;
                ++next_;
            }
        }
        if (next_ < seq) {
            lost += seq - next_;
            next_ = seq;
        }
        deliver_run(deliver);
        return lost;
    }

    std::optional<Gap> gap() const {
        if (buffered_ == 0) return std::nullopt;
        std::uint64_t last = next_;
        while (!slots_[(last + 1) % slots_.size()].full) ++last;
        return Gap{next_, last, highest_[0] > last && highest_[1] > last};
    }

    std::uint64_t next_seq() const { return next_; }
    std::size_t buffered() const { return buffered_; }

private:
    struct Slot {
        Packet packet{};
        bool full = false;
    };

    // Buffered packets lie strictly between next_ and next_ + window, so no two of them share a slot.
    Slot& slot(std::uint64_t seq) { return slots_[seq % slots_.size()]; }

    template <class Deliver>
    void deliver_next(Deliver& deliver) {
        Slot& s = slot(next_);
        s.full = false;
        --buffered_;
        ++next_;
        deliver(static_cast<const Packet&>(s.packet));
    }

    template <class Deliver>
    void deliver_run(Deliver& deliver) {
        while (buffered_ > 0 && slot(next_).full) deliver_next(deliver);
    }

    std::uint64_t next_;
    std::size_t buffered_ = 0;
    std::array<std::uint64_t, 2> highest_{};  // highest seq seen on each line
    std::vector<Slot> slots_;
};
