#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

class Candles {
public:
    // Lights a candle that will burn for this many seconds.
    bool light(std::uint64_t id, std::int64_t seconds) {
        (void)id, (void)seconds;
        return false;  // TODO
    }

    // One second passes. Returns the ids of the candles that have just gone out.
    std::vector<std::uint64_t> tick() {
        return {};  // TODO
    }

    // How many candles are still burning.
    std::size_t burning() const { return 0; }  // TODO
};
