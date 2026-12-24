#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

struct PositionKey {
    std::uint32_t account;
    std::uint32_t instrument;
    bool operator==(const PositionKey&) const {
        return false;  // TODO
    }
};

template <>
struct std::hash<PositionKey> {
    std::size_t operator()(const PositionKey& k) const noexcept {
        return std::hash<std::uint32_t>{}(k.account) ^ std::hash<std::uint32_t>{}(k.instrument);  // TODO
    }
};
