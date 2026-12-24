#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

class StreamReassembler {
public:
    explicit StreamReassembler(std::uint32_t first_seq) { (void)first_seq; }  // TODO

    std::string on_segment(std::uint32_t seq, std::string_view data) {
        (void)seq, (void)data;  // TODO
        return {};
    }

    std::uint32_t next_seq() const { return 0; }  // TODO
    std::size_t buffered() const { return 0; }    // TODO
};
