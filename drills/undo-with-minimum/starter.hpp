#pragma once
#include <cstdint>
#include <optional>

class PnlLog {
public:
    void record(std::int64_t pnl) {
        (void)pnl;  // TODO
    }

    bool undo() { return false; }  // TODO

    std::optional<std::int64_t> latest() const { return std::nullopt; }  // TODO

    std::optional<std::int64_t> lowest() const { return std::nullopt; }  // TODO
};
