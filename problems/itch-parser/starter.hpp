#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

struct AddOrder {
    std::uint64_t time;
    std::uint64_t id;
    char side;
    std::uint32_t qty;
    std::string_view symbol;  // points into the input buffer
    std::uint32_t price;
};
struct Execute { std::uint64_t time; std::uint64_t id; std::uint32_t qty; };
struct Cancel { std::uint64_t time; std::uint64_t id; std::uint32_t qty; };
struct Delete { std::uint64_t time; std::uint64_t id; };

enum class ParseStatus { complete, need_more, bad_length, bad_field };

struct ParseResult {
    ParseStatus status;
    std::size_t consumed;  // bytes the caller can discard
    std::size_t handled;   // messages passed to the handler
    std::size_t unknown;   // messages skipped because of their type
};

template <class Handler>
ParseResult parse(std::span<const std::byte> buffer, Handler&& handler) {
    // TODO
    (void)buffer;
    (void)handler;
    return {ParseStatus::complete, 0, 0, 0};
}
