#pragma once
#include <concepts>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>

template <class T>
concept Encodable = true;  // TODO

template <Encodable T>
std::string encode(const T& value) {
    (void)value;  // TODO: one overload, or one branch, for each kind of type
    return "";
}
