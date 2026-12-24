#pragma once
#include <cstdint>
#include <optional>
#include <vector>

class RouteTable {
public:
    void add(std::uint32_t network, int prefix, int port) {
        remove(network, prefix);
        routes_.push_back({network, prefix, port});
    }

    bool remove(std::uint32_t network, int prefix) {
        return std::erase_if(routes_, [&](const Route& r) { return r.network == network && r.prefix == prefix; }) > 0;
    }

    std::optional<int> lookup(std::uint32_t address) const {
        const Route* best = nullptr;
        for (const Route& r : routes_) {
            const std::uint32_t mask = r.prefix == 0 ? 0 : ~std::uint32_t{0} << (32 - r.prefix);
            if ((address & mask) == r.network && (!best || r.prefix > best->prefix)) best = &r;
        }
        return best ? std::optional<int>(best->port) : std::nullopt;
    }

private:
    struct Route { std::uint32_t network; int prefix; int port; };
    std::vector<Route> routes_;
};
