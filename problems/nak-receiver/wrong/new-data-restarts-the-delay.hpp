#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct Config {
    std::uint64_t first_seq = 1;
    std::size_t window = 1024;
    std::uint64_t nak_delay = 0;
    std::uint64_t retry_interval = 1;
    int max_naks = 3;
    std::uint64_t max_nak_count = 64;
};

class NakReceiver {
public:
    explicit NakReceiver(const Config& config)
        : config_(config), slots_(config.window), next_(config.first_seq), known_end_(config.first_seq) {}

    template <class Handler>
    void on_data(std::uint64_t now, std::uint64_t seq, std::string_view payload, Handler& handler) {
        if (seq < next_) return;
        if (seq - next_ >= config_.window) {
            extend(now, seq);
            return;
        }
        extend(now, seq + 1);  // seq is now missing or held, like everything before it
        Slot& s = slot(seq);
        if (s.held) return;
        s.held = true;
        s.payload.assign(payload);  // reuses the slot's memory
        deliver_ready(handler);
    }

    void on_heartbeat(std::uint64_t now, std::uint64_t next_unsent) { extend(now, next_unsent); }

    template <class Handler>
    void on_timer(std::uint64_t now, Handler& handler) {
        // A lower missing message has never been asked for less often than a higher one, so losses are
        // always at the front.
        while (is_lost(next_, now)) {
            const std::uint64_t first = next_;
            while (is_lost(next_, now)) ++next_;
            handler.on_lost(first, next_ - first);
            deliver_ready(handler);
        }

        std::uint64_t first = 0, count = 0;  // the request being built
        auto send = [&] {
            if (count > 0) handler.on_nak(first, count);
            count = 0;
        };
        for (std::uint64_t seq = next_; seq < known_end_; ++seq) {
            Slot& s = slot(seq);
            if (s.held || s.due > now) {
                send();
                continue;
            }
            s.due = now + config_.retry_interval;
            ++s.naks;
            if (count == config_.max_nak_count) send();
            if (count++ == 0) first = seq;
        }
        send();
    }

    std::uint64_t next_seq() const { return next_; }

    std::optional<std::uint64_t> next_deadline() const {
        std::optional<std::uint64_t> earliest;
        for (std::uint64_t seq = next_; seq < known_end_; ++seq) {
            const Slot& s = slot(seq);
            if (!s.held && (!earliest || s.due < *earliest)) earliest = s.due;
        }
        return earliest;
    }

private:
    struct Slot {
        bool held = false;      // otherwise it's missing, if the sequence number is known at all
        int naks = 0;
        std::uint64_t due = 0;
        std::string payload;
    };
    Slot& slot(std::uint64_t seq) { return slots_[seq % slots_.size()]; }
    const Slot& slot(std::uint64_t seq) const { return slots_[seq % slots_.size()]; }

    // Marks messages from the known end up to `end` as missing, within the window.
    void extend(std::uint64_t now, std::uint64_t end) {
        end = std::min(end, next_ + config_.window);
        if (known_end_ < end)
            for (std::uint64_t seq = next_; seq < known_end_; ++seq)
                if (slot(seq).naks == 0) slot(seq).due = now + config_.nak_delay;
        for (; known_end_ < end; ++known_end_) {
            Slot& s = slot(known_end_);
            s.held = false;
            s.naks = 0;
            s.due = now + config_.nak_delay;
        }
    }

    bool is_lost(std::uint64_t seq, std::uint64_t now) const {
        if (seq >= known_end_) return false;
        const Slot& s = slot(seq);
        return !s.held && s.due <= now && s.naks >= config_.max_naks;
    }

    template <class Handler>
    void deliver_ready(Handler& handler) {
        while (next_ < known_end_ && slot(next_).held) {
            handler.on_message(next_, std::string_view(slot(next_).payload));
            ++next_;
        }
    }

    Config config_;
    std::vector<Slot> slots_;   // for [next_, known_end_), indexed by seq % window
    std::uint64_t next_;
    std::uint64_t known_end_;
};
