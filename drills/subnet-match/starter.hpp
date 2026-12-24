#pragma once
#include <cstdint>
#include <optional>
#include <string_view>

struct Subnet {
    std::uint32_t network;
    int prefix;
};

inline std::optional<std::uint32_t> parse_ipv4(std::string_view text) {
    (void)text;  // TODO
    return std::nullopt;
}

inline std::optional<Subnet> parse_cidr(std::string_view text) {
    (void)text;  // TODO
    return std::nullopt;
}

inline bool contains(Subnet subnet, std::uint32_t address) {
    (void)subnet, (void)address;  // TODO
    return false;
}
