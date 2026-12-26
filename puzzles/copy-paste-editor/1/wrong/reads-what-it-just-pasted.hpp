#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

class Document {
public:
    bool insert(std::int64_t to, std::string_view text) {
        if (to < 0 || to > size()) return false;
        text_.insert(static_cast<std::size_t>(to), text);
        return true;
    }

    bool copy(std::int64_t from, std::int64_t length, std::int64_t to) {
        if (from < 0 || from > size() || length < 0 || length > size() - from) return false;
        if (to < 0 || to > size()) return false;
        for (std::int64_t i = 0; i < length; ++i) {
            text_.insert(static_cast<std::size_t>(to + i), 1, text_[static_cast<std::size_t>(from + i)]);
        }
        return true;
    }

    std::int64_t size() const { return static_cast<std::int64_t>(text_.size()); }

    std::optional<char> at(std::int64_t k) const {
        if (k < 0 || k >= size()) return std::nullopt;
        return text_[static_cast<std::size_t>(k)];
    }

private:
    std::string text_;
};
