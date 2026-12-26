#pragma once
#include <cstdint>
#include <optional>

class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed) { (void)n, (void)seed; }  // TODO

    // Hands out the next ticket.
    std::optional<std::uint64_t> next() { return std::nullopt; }  // TODO
};
