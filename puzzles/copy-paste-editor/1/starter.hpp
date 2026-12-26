#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

class Document {
public:
    // Types text at position `to`. Returns false, and changes nothing, if there's no such position.
    bool insert(std::int64_t to, std::string_view text) {
        (void)to, (void)text;
        return false;  // TODO
    }

    // Copies `length` characters starting at `from`, and pastes them at `to`.
    bool copy(std::int64_t from, std::int64_t length, std::int64_t to) {
        (void)from, (void)length, (void)to;
        return false;  // TODO
    }

    std::int64_t size() const { return 0; }  // TODO

    // The character at position k, or nothing if there isn't one.
    std::optional<char> at(std::int64_t k) const {
        (void)k;
        return std::nullopt;  // TODO
    }
};
