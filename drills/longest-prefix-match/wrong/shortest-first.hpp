#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>

class RouteTable {
public:
    void add(std::uint32_t network, int prefix, int port) {
        by_length_[static_cast<std::size_t>(prefix)][network] = port;
    }

    bool remove(std::uint32_t network, int prefix) {
        return by_length_[static_cast<std::size_t>(prefix)].erase(network) > 0;
    }

    std::optional<int> lookup(std::uint32_t address) const {
        for (int prefix = 0; prefix <= 32; ++prefix) {
            const auto& routes = by_length_[static_cast<std::size_t>(prefix)];
            if (routes.empty()) continue;  // most lengths are unused in practice
            if (auto it = routes.find(address & mask(prefix)); it != routes.end()) return it->second;
        }
        return std::nullopt;
    }

private:
    static std::uint32_t mask(int prefix) { return prefix == 0 ? 0 : ~std::uint32_t{0} << (32 - prefix); }

    std::array<std::unordered_map<std::uint32_t, int>, 33> by_length_;
};
