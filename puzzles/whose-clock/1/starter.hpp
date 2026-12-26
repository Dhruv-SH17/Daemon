#pragma once
#include <cstdint>
#include <optional>
#include <vector>

struct Message {
    int from, to;           // machine numbers
    std::int64_t sent;      // read from the sender's clock
    std::int64_t received;  // read from the receiver's clock
};

struct Range {
    std::optional<std::int64_t> lowest, highest;  // empty: no limit on that side
    bool operator==(const Range&) const = default;
};

class Clocks {
public:
    Clocks(int machines, const std::vector<Message>& messages) {
        (void)machines, (void)messages;  // TODO
    }

    // How far b's clock is ahead of a's. Empty if the log can't be true.
    std::optional<Range> gap(int a, int b) const {
        (void)a, (void)b;
        return Range{};  // TODO
    }
};
