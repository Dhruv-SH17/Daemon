#pragma once
#include <cstdint>

struct alignas(64) Instrument {
    // Hot: 45 bytes, all on the first line.
    std::int64_t bid;
    std::int64_t ask;
    std::uint64_t last_seq;
    double tick_size;
    std::int32_t bid_qty;
    std::int32_t ask_qty;
    std::uint32_t id;
    bool halted;

    // Cold.
    char currency[4];
    char symbol[24];
    std::uint64_t prev_volume;
    double limit_up;
    double limit_down;
};
