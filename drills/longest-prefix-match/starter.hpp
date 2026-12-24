#pragma once
#include <cstdint>
#include <optional>

class RouteTable {
public:
    void add(std::uint32_t network, int prefix, int port) {
        (void)network, (void)prefix, (void)port;  // TODO
    }

    bool remove(std::uint32_t network, int prefix) {
        (void)network, (void)prefix;  // TODO
        return false;
    }

    std::optional<int> lookup(std::uint32_t address) const {
        (void)address;  // TODO
        return std::nullopt;
    }
};
