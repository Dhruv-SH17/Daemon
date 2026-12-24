#pragma once
#include <cstdint>

struct alignas(64) Instrument {
    bool halted;               // hot
    double tick_size;          // hot
    char symbol[24];
    std::int64_t bid;          // hot
    std::int32_t bid_qty;      // hot
    char currency[4];
    std::int64_t ask;          // hot
    std::int32_t ask_qty;      // hot
    std::uint64_t prev_volume;
    std::uint64_t last_seq;    // hot
    double limit_up;
    std::uint32_t id;          // hot
    double limit_down;
};
