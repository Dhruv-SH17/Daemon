// Checks each message just before passing it on, so the handler sees the start of a bad packet.
#pragma once
#include "types.hpp"
#include <array>
#include <cstring>
#include <optional>
#include <span>
#include <utility>
#include <vector>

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

    explicit FeedHandler(Handler& handler) : handler_(handler), held_(kWindow) {}

    void on_packet(std::span<const std::byte> packet) {
        if (packet.size() < kHeader || packet.size() > kMaxPacket) return void(++stats_.malformed);
        const std::uint64_t seq = read<std::uint64_t>(packet, 0);
        if (seq < next_) return void(++stats_.duplicates);
        if (seq - next_ >= kWindow) skip_to(seq);
        if (seq > next_) {
            Held& h = held_[seq % kWindow];
            if (h.size > 0) return void(++stats_.duplicates);
            std::memcpy(h.bytes.data(), packet.data(), packet.size());
            h.size = packet.size(), ++waiting_;
            return;
        }
        deliver(packet);
        release();
    }

    void give_up() {
        if (waiting_ == 0) return;
        while (held_[next_ % kWindow].size == 0) ++next_, ++stats_.lost;
        handler_.on_gap();
        release();
    }

    bool waiting() const { return waiting_ > 0; }
    std::uint64_t next_seq() const { return next_; }
    const FeedStats& stats() const { return stats_; }

private:
    struct Held {
        std::size_t size = 0;
        std::array<std::byte, kMaxPacket> bytes;
    };
    static constexpr std::size_t kHeader = 10;

    template <class T>
    static T read(std::span<const std::byte> b, std::size_t at) {
        std::uint64_t v = 0;
        for (std::size_t i = 0; i < sizeof(T); ++i) v = v << 8 | std::to_integer<std::uint64_t>(b[at + i]);
        return static_cast<T>(v);
    }

    static std::size_t needed(char type) {
        switch (type) {
            case 'A': return 32;
            case 'E': case 'X': return 23;
            case 'D': return 19;
            case 'R': case 'F': return 11;
            default: return 1;
        }
    }

    // Checks everything first, so that the handler never sees half a packet, and decoding needs no checks.
    static bool well_formed(std::span<const std::byte> p) {
        if (p.size() < kHeader || p.size() > kMaxPacket) return false;
        std::size_t at = kHeader;
        for (unsigned n = read<std::uint16_t>(p, 8); n > 0; --n) {
            if (p.size() - at < 3) return false;
            const std::size_t length = read<std::uint16_t>(p, at);
            at += 2;
            if (length > p.size() - at || length < needed(read<char>(p, at))) return false;
            if (read<char>(p, at) == 'A') {
                const char side = read<char>(p, at + 19);
                if (side != 'B' && side != 'S') return false;
            }
            at += length;
        }
        return at == p.size();
    }

    void deliver(std::span<const std::byte> p) {
        std::size_t at = kHeader;
        for (unsigned n = read<std::uint16_t>(p, 8); n > 0; --n) {
            if (p.size() - at < 3) return void(++stats_.malformed);
            const std::size_t length = read<std::uint16_t>(p, at);
            if (length > p.size() - at - 2 || length < needed(read<char>(p, at + 2))) return void(++stats_.malformed);
            decode(p.subspan(at + 2, length));
            at += 2 + length;
        }
        ++next_, ++stats_.delivered;
    }

    void decode(std::span<const std::byte> b) {
        const char type = read<char>(b, 0);
        if (needed(type) == 1) return;  // a type we don't know
        const auto instrument = read<Instrument>(b, 1);
        const auto time = read<std::uint64_t>(b, 3);
        if (type == 'R') return handler_.on(RefreshBegin{instrument, time});
        if (type == 'F') return handler_.on(RefreshEnd{instrument, time});
        const auto id = read<std::uint64_t>(b, 11);
        switch (type) {
            case 'A': return handler_.on(AddOrder{instrument, time, id, read<char>(b, 19) == 'B' ? Side::buy : Side::sell, read<Qty>(b, 20), read<Price>(b, 24)});
            case 'E': return handler_.on(Execute{instrument, time, id, read<Qty>(b, 19)});
            case 'X': return handler_.on(Reduce{instrument, time, id, read<Qty>(b, 19)});
            default: return handler_.on(Delete{instrument, time, id});
        }
    }

    // The packet is too far ahead to hold, so there's no hope for the missing ones. What's held goes first, in order.
    void skip_to(std::uint64_t seq) {
        ++stats_.too_far;
        while (waiting_ > 0) give_up();
        if (next_ == seq) return;
        stats_.lost += seq - next_, next_ = seq;
        handler_.on_gap();
    }

    void release() {
        while (waiting_ > 0) {
            Held& h = held_[next_ % kWindow];
            if (h.size == 0) return;
            deliver({h.bytes.data(), std::exchange(h.size, 0)});
            --waiting_;
        }
    }

    Handler& handler_;
    std::vector<Held> held_;  // by sequence number, modulo the window
    std::size_t waiting_ = 0;
    std::uint64_t next_ = 1;
    FeedStats stats_;
};
