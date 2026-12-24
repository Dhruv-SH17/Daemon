#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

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
    explicit NakReceiver(const Config& config) { (void)config; }  // TODO

    template <class Handler>
    void on_data(std::uint64_t now, std::uint64_t seq, std::string_view payload, Handler& handler) {
        (void)now, (void)seq, (void)payload, (void)handler;  // TODO
    }

    void on_heartbeat(std::uint64_t now, std::uint64_t next_unsent) {
        (void)now, (void)next_unsent;  // TODO
    }

    template <class Handler>
    void on_timer(std::uint64_t now, Handler& handler) {
        (void)now, (void)handler;  // TODO
    }

    std::uint64_t next_seq() const { return 0; }                                  // TODO
    std::optional<std::uint64_t> next_deadline() const { return std::nullopt; }   // TODO
};
