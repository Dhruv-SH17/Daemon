#pragma once
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

struct Subnet {
    std::uint32_t network;
    int prefix;
};

namespace detail {
// Takes a number from the front of text.
inline std::optional<unsigned> take_number(std::string_view& text, unsigned max) {
    unsigned value = 0;
    const char* begin = text.data();
    const auto [end, error] = std::from_chars(begin, begin + text.size(), value);
    if (error != std::errc{} || value > max) return std::nullopt;
    const auto digits = static_cast<std::size_t>(end - begin);
    if (digits > 1 && text[0] == '0') return std::nullopt;
    text.remove_prefix(digits);
    return value;
}
inline std::uint32_t mask(int prefix) {
    return prefix == 0 ? 0 : ~std::uint32_t{0} << (32 - prefix);  // a shift by 32 would be undefined
}
}  // namespace detail

inline std::optional<std::uint32_t> parse_ipv4(std::string_view text) {
    std::uint32_t address = 0;
    for (int i = 0; i < 4; ++i) {
        if (i > 0) {
            if (text.empty() || text[0] != '.') return std::nullopt;
            text.remove_prefix(1);
        }
        const auto octet = detail::take_number(text, 255);
        if (!octet) return std::nullopt;
        address = address << 8 | *octet;
    }
    if (!text.empty()) return std::nullopt;
    return address;
}

inline std::optional<Subnet> parse_cidr(std::string_view text) {
    const auto slash = text.find('/');
    if (slash == std::string_view::npos) return std::nullopt;
    const auto address = parse_ipv4(text.substr(0, slash));
    text.remove_prefix(slash + 1);
    const auto prefix = detail::take_number(text, 32);
    if (!address || !prefix || !text.empty()) return std::nullopt;
    const int bits = static_cast<int>(*prefix);
    return Subnet{*address & detail::mask(bits), bits};
}

inline bool contains(Subnet subnet, std::uint32_t address) {
    return (address & detail::mask(subnet.prefix)) == subnet.network;
}
