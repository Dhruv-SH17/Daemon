#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <immintrin.h>
#include <optional>
#include <span>
#include <string_view>

struct FixField {
    std::uint32_t tag;        // the number before '='
    std::uint32_t value_pos;  // offset of the value's first byte in the message
    std::uint32_t value_len;  // length of the value, without the SOH
};

namespace detail {

// Bit i is set if p[i] == c, for the 64 bytes at p.
inline std::uint64_t match_mask(const char* p, char c) {
    const __m256i needle = _mm256_set1_epi8(c);
    const __m256i lo = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
    const __m256i hi = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p + 32));
    // movemask returns int. Go through uint32_t, or a set top bit would be sign-extended.
    const auto m_lo = static_cast<std::int64_t>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(lo, needle)));
    const auto m_hi = static_cast<std::uint32_t>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(hi, needle)));
    return std::uint64_t{m_hi} << 32 | static_cast<std::uint64_t>(m_lo);
}

// 1 to 9 digits without a leading zero. Returns 0 if invalid.
inline std::uint32_t parse_tag(const char* p, std::size_t len) {
    if (len == 0 || len > 9 || *p == '0') return 0;
    std::uint32_t tag = 0;
    for (std::size_t i = 0; i < len; ++i) {
        const auto d = static_cast<unsigned>(p[i] - '0');
        if (d > 9) return 0;
        tag = tag * 10 + d;
    }
    return tag;
}

}  // namespace detail

inline std::optional<std::size_t> index_fields(std::string_view msg, std::span<FixField> out) {
    constexpr char kSoh = '\x01';
    constexpr std::size_t kBlock = 64;
    constexpr std::size_t kNoEquals = ~std::size_t{0};

    std::size_t count = 0;
    std::size_t start = 0;           // where the current field begins
    std::size_t equals = kNoEquals;  // its first '=', if seen. Both carry over between blocks

    for (std::size_t base = 0; base < msg.size(); base += kBlock) {
        const char* block = msg.data() + base;
        char tail[kBlock];
        if (msg.size() - base < kBlock) {  // copy the tail, so that no load runs past the message
            std::memset(tail, 0, kBlock);
            std::memcpy(tail, block, msg.size() - base);
            block = tail;
        }
        std::uint64_t eqs = detail::match_mask(block, '=');

        for (std::uint64_t sohs = detail::match_mask(block, kSoh); sohs != 0; sohs &= sohs - 1) {
            const std::uint64_t before = (sohs & -sohs) - 1;  // the bits below the lowest SOH left
            const std::size_t soh = base + static_cast<std::size_t>(std::countr_zero(sohs));
            if (equals == kNoEquals) {
                if ((eqs & before) == 0) return std::nullopt;
                equals = base + static_cast<std::size_t>(std::countr_zero(eqs));
            }
            eqs &= ~before;  // drop this field's '=' signs, including any inside its value

            const std::uint32_t tag = detail::parse_tag(msg.data() + start, equals - start);
            if (tag == 0 || equals + 1 == soh || count == out.size()) return std::nullopt;
            out[count++] = {tag, static_cast<std::uint32_t>(equals + 1), static_cast<std::uint32_t>(soh - equals - 1)};
            start = soh + 1;
            equals = kNoEquals;
        }
        // The field that continues into the next block may already have its '='.
        if (equals == kNoEquals && eqs != 0) equals = base + static_cast<std::size_t>(std::countr_zero(eqs));
    }
    if (start != msg.size()) return std::nullopt;  // the last field has no SOH
    return count;
}
