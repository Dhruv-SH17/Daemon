#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

struct PositionKey {
    std::uint32_t account;
    std::uint32_t instrument;
    bool operator==(const PositionKey&) const = default;
};

template <>
struct std::hash<PositionKey> {
    std::size_t operator()(const PositionKey& k) const noexcept {
        return k.account ^ k.instrument;
    }
};
