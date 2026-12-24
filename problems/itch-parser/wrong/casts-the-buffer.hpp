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

namespace detail {

// Reads N big-endian bytes, at any alignment.
template <std::size_t N>
std::uint64_t load_be(const std::byte* p) {
    static_assert(N <= 8);
    std::uint64_t v = 0;
    if constexpr (N == 4) return __builtin_bswap32(*reinterpret_cast<const std::uint32_t*>(p));
    for (std::size_t i = 0; i < N; ++i) v = v << 8 | std::to_integer<std::uint64_t>(p[i]);
    return v;
}

inline std::uint32_t load_u32(const std::byte* p) { return static_cast<std::uint32_t>(load_be<4>(p)); }

// Smallest valid body for a type, or 0 if the type is unknown.
inline std::size_t min_body(char type) {
    switch (type) {
        case 'A': return 32;
        case 'E':
        case 'X': return 19;
        case 'D': return 15;
        default: return 0;
    }
}

inline std::string_view load_symbol(const std::byte* p) {
    const std::string_view s(reinterpret_cast<const char*>(p), 8);  // char may alias anything
    return s.substr(0, s.find_last_not_of(' ') + 1);                // npos + 1 == 0 when it's all spaces
}

}  // namespace detail

template <class Handler>
ParseResult parse(std::span<const std::byte> buffer, Handler&& handler) {
    ParseResult r{ParseStatus::complete, 0, 0, 0};
    const auto stop = [&r](ParseStatus s) {
        r.status = s;
        return r;
    };

    while (r.consumed < buffer.size()) {
        const std::size_t left = buffer.size() - r.consumed;
        if (left < 2) return stop(ParseStatus::need_more);
        const std::byte* p = buffer.data() + r.consumed;
        const std::size_t length = detail::load_be<2>(p);
        if (length == 0) return stop(ParseStatus::bad_length);
        if (left - 2 < length) return stop(ParseStatus::need_more);

        const std::byte* body = p + 2;
        const char type = std::to_integer<char>(body[0]);
        const std::size_t need = detail::min_body(type);
        if (need == 0) {
            ++r.unknown;
            r.consumed += 2 + length;
            continue;
        }
        if (length < need) return stop(ParseStatus::bad_length);

        // Every offset below is inside `need`, which is inside `length`, which is inside the buffer.
        const std::uint64_t time = detail::load_be<6>(body + 1);
        const std::uint64_t id = detail::load_be<8>(body + 7);
        switch (type) {
            case 'A': {
                const char side = std::to_integer<char>(body[15]);
                if (side != 'B' && side != 'S') return stop(ParseStatus::bad_field);
                handler.on(AddOrder{time, id, side, detail::load_u32(body + 16), detail::load_symbol(body + 20),
                                    detail::load_u32(body + 28)});
                break;
            }
            case 'E': handler.on(Execute{time, id, detail::load_u32(body + 15)}); break;
            case 'X': handler.on(Cancel{time, id, detail::load_u32(body + 15)}); break;
            case 'D': handler.on(Delete{time, id}); break;
        }
        ++r.handled;
        r.consumed += 2 + length;
    }
    return r;
}
