#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>

class StreamReassembler {
public:
    explicit StreamReassembler(std::uint32_t first_seq) : first_seq_(first_seq) {}

    std::string on_segment(std::uint32_t seq, std::string_view data) {
        const std::int64_t begin = next_ + static_cast<std::int32_t>(seq - next_seq());
        held_.emplace(begin, data);  // ignores a longer copy that starts at the same place
        std::string out;
        while (!held_.empty() && held_.begin()->first <= next_) {
            const auto& [at, text] = *held_.begin();
            const auto old = static_cast<std::size_t>(next_ - at);
            if (old < text.size()) {
                out += text.substr(old);
                next_ = at + static_cast<std::int64_t>(text.size());
            }
            held_.erase(held_.begin());
        }
        return out;
    }

    std::uint32_t next_seq() const { return first_seq_ + static_cast<std::uint32_t>(next_); }
    std::size_t buffered() const {
        std::size_t n = 0;
        for (const auto& [at, text] : held_) n += text.size();
        return n;
    }

private:
    std::uint32_t first_seq_;
    std::int64_t next_ = 0;
    std::map<std::int64_t, std::string> held_;
};
