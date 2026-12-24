#pragma once
#include <concepts>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>

template <class T> concept Text = std::convertible_to<const T&, std::string_view>;
template <class T> concept Flag = std::same_as<T, bool>;
template <class T> concept Letter = std::same_as<T, char>;
template <class T> concept Number = std::integral<T> && !Flag<T> && !Letter<T>;
template <class T> concept Enum = std::is_enum_v<T>;

template <class T> concept Scalar = Text<T> || Flag<T> || Letter<T> || Number<T> || Enum<T>;

// A string is a range of char too, so text has to be excluded here.
// The last line rejects ranges of proxies. It looks at T&, because a const std::vector<bool> gives plain bools.
template <class T>
concept List = !Text<T> && std::ranges::input_range<const T&> && Scalar<std::ranges::range_value_t<const T&>> &&
               std::same_as<std::remove_cvref_t<std::ranges::range_reference_t<T&>>,
                            std::ranges::range_value_t<const T&>>;

template <class T> concept Encodable = Scalar<T> || List<T>;

template <Scalar T>
std::string encode(const T& value) {
    if constexpr (Text<T>) return std::string(std::string_view(value));
    else if constexpr (Flag<T>) return value ? "Y" : "N";
    else if constexpr (Letter<T>) return std::string(1, value);
    else if constexpr (Number<T>) return std::to_string(value);
    else return encode(static_cast<std::underlying_type_t<T>>(value));
}

template <List T>
std::string encode(const T& values) {
    std::string out;
    bool first = true;
    for (const auto& v : values) {
        if (!first) out += ',';
        first = false;
        out += encode(v);
    }
    return out;
}
