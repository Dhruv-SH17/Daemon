#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <type_traits>

template <class... Ts> struct TypeList {};
template <auto... Vs> struct ValueList {};

inline constexpr std::size_t npos = static_cast<std::size_t>(-1);
inline constexpr std::uint8_t kNoMessage = 0xFF;

namespace detail {

// The primary templates are left undefined, so that passing anything but a list is a compile error.
template <class List> struct ListOps;
template <class... Ts>
struct ListOps<TypeList<Ts...>> {
    template <class T>
    static constexpr bool contains = (std::is_same_v<Ts, T> || ...);  // false for an empty pack

    template <class T>
    static constexpr std::size_t index_of() {
        std::size_t i = 0;
        // Stops at the first match, leaving i at its position.
        const bool found = ((std::is_same_v<Ts, T> || (++i, false)) || ...);
        return found ? i : npos;
    }

    static constexpr std::array<std::uint8_t, 256> make_type_table() {
        static_assert(sizeof...(Ts) < kNoMessage, "positions must fit below kNoMessage");
        std::array<std::uint8_t, 256> table{};
        table.fill(kNoMessage);
        [[maybe_unused]] std::uint8_t position = 0;
        ((table[Ts::kType] = position++), ...);
        return table;
    }
};

template <auto V, class List> struct Prepend;
template <auto V, auto... Vs>
struct Prepend<V, ValueList<Vs...>> { using type = ValueList<V, Vs...>; };

template <class List> struct Unique;
template <> struct Unique<ValueList<>> { using type = ValueList<>; };
template <auto V> struct Unique<ValueList<V>> { using type = ValueList<V>; };
// Two equal values in front: drop one. This is more specialised than the case below, so it wins.
template <auto V, auto... Rest>
struct Unique<ValueList<V, V, Rest...>> : Unique<ValueList<V, Rest...>> {};
// Two different values in front: keep the first.
template <auto V, auto W, auto... Rest>
struct Unique<ValueList<V, W, Rest...>> : std::conditional_t<((V == W) || ... || (V == Rest)), Unique<ValueList<W, Rest...>>,  // BUG: drops non-adjacent ones too
                                                   Prepend<V, typename Unique<ValueList<W, Rest...>>::type>> {};

template <class Msg, class Handler>
bool decode_and_call(std::span<const std::byte> body, Handler& handler) {
    if (body.size() < sizeof(Msg)) return false;
    Msg msg;
    std::memcpy(&msg, body.data(), sizeof(Msg));  // the packet isn't aligned for Msg, so a cast would be undefined
    handler(static_cast<const Msg&>(msg));
    return true;
}

// One function per message, in list order.
template <class List, class Handler> struct Decoders;
template <class... Msgs, class Handler>
struct Decoders<TypeList<Msgs...>, Handler> {
    using Fn = bool (*)(std::span<const std::byte>, Handler&);
    static constexpr std::array<Fn, sizeof...(Msgs)> table{&decode_and_call<Msgs, Handler>...};
};

}  // namespace detail

template <class List, class T>
inline constexpr bool contains_v = detail::ListOps<List>::template contains<T>;

template <class List, class T>
inline constexpr std::size_t index_of_v = detail::ListOps<List>::template index_of<T>();

template <class List>
using remove_adjacent_duplicates_t = typename detail::Unique<List>::type;

template <class List>
inline constexpr std::array<std::uint8_t, 256> type_table = detail::ListOps<List>::make_type_table();

// Decodes one packet: a code byte, then the message's bytes. Returns whether the handler was called.
template <class List, class Handler>
bool dispatch(std::span<const std::byte> packet, Handler&& handler) {
    if (packet.empty()) return false;
    const std::uint8_t position = type_table<List>[std::to_integer<std::uint8_t>(packet[0])];
    if (position == kNoMessage) return false;
    return detail::Decoders<List, std::remove_reference_t<Handler>>::table[position](packet.subspan(1), handler);
}
