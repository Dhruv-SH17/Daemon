#pragma once
#include <cstdint>
#include <optional>
#include <vector>

struct Message { std::uint64_t seq; std::int64_t value; };
struct Gap { std::uint64_t first, last; };

class Sequencer {
public:
    Message publish(std::int64_t value) {
        return {0, value};  // TODO
    }
    std::vector<Message> replay(std::uint64_t first, std::uint64_t last) const {
        (void)first, (void)last;  // TODO
        return {};
    }
};

class Replica {
public:
    std::optional<Gap> receive(const Message& m) {
        (void)m;  // TODO
        return std::nullopt;
    }
    std::uint64_t applied() const { return 0; }  // TODO
    std::uint64_t state() const { return 0; }    // TODO
};
