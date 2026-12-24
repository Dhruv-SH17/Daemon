#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <string>
#include <string_view>

class StreamReassembler {
public:
    explicit StreamReassembler(std::uint32_t first_seq) : first_seq_(first_seq) {}

    std::string on_segment(std::uint32_t seq, std::string_view data) {
        // Work with 64-bit stream offsets, so that nothing below has to think about wrapping.
        const auto distance = std::int64_t{static_cast<std::int32_t>(seq - next_seq())};
        const std::int64_t begin = next_ + distance;
        if (begin < next_) {
            const auto old = static_cast<std::size_t>(next_ - begin);
            if (old >= data.size()) return {};
            data.remove_prefix(old);
            store(next_, data);
        } else {
            store(begin, data);
        }
        return take_ready();
    }

    std::uint32_t next_seq() const { return first_seq_ + static_cast<std::uint32_t>(next_); }
    std::size_t buffered() const { return buffered_; }

private:
    using Map = std::map<std::int64_t, std::string>;  // entries never overlap

    static std::int64_t end_of(Map::const_iterator it) {
        return it->first + static_cast<std::int64_t>(it->second.size());
    }

    // Stores the parts of data that aren't held yet.
    void store(std::int64_t begin, std::string_view data) {
        const std::int64_t end = begin + static_cast<std::int64_t>(data.size());
        auto piece = [&, start = begin](std::int64_t from, std::int64_t to) {
            return std::string(data.substr(static_cast<std::size_t>(from - start), static_cast<std::size_t>(to - from)));
        };
        auto it = held_.upper_bound(begin);
        if (it != held_.begin()) begin = std::max(begin, end_of(std::prev(it)));
        while (begin < end) {
            const std::int64_t hole_end = it == held_.end() ? end : std::min(end, it->first);
            if (begin < hole_end) {
                held_.emplace_hint(it, begin, piece(begin, hole_end));
                buffered_ += static_cast<std::size_t>(hole_end - begin);
            }
            if (it == held_.end()) break;
            begin = end_of(it);
            ++it;
        }
    }

    std::string take_ready() {
        std::string out;
        for (auto it = held_.begin(); it != held_.end() && it->first == next_ && out.empty(); it = held_.erase(it)) {
            out += it->second;
            next_ = end_of(it);
        }
        buffered_ -= out.size();
        return out;
    }

    std::uint32_t first_seq_;
    std::int64_t next_ = 0;  // offset of the next byte to return
    std::size_t buffered_ = 0;
    Map held_;
};
