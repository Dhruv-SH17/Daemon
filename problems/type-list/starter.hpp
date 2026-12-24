#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

template <class... Ts> struct TypeList {};
template <auto... Vs> struct ValueList {};

inline constexpr std::size_t npos = static_cast<std::size_t>(-1);
inline constexpr std::uint8_t kNoMessage = 0xFF;

// You can add specialisations, or replace each right-hand side with a helper of your own.

// TODO: is T one of the types in List?
template <class List, class T>
inline constexpr bool contains_v = false;

// TODO: the position of the first T in List, or npos.
template <class List, class T>
inline constexpr std::size_t index_of_v = 0;

// TODO: reduce each run of equal neighbours to one value.
template <class List>
using remove_adjacent_duplicates_t = List;

// TODO: message code -> position in List, or kNoMessage.
template <class List>
inline constexpr std::array<std::uint8_t, 256> type_table{};

// Decodes one packet: a code byte, then the message's bytes. Returns whether the handler was called.
template <class List, class Handler>
bool dispatch(std::span<const std::byte> packet, Handler&& handler) {
    // TODO
    (void)packet;
    (void)handler;
    return false;
}
