#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class Document {
public:
    bool insert(std::int64_t to, std::string_view text) {
        if (to < 0 || to > size_) return false;
        const auto length = static_cast<std::int64_t>(text.size());
        edits_.push_back({to, length, 0, std::string(text)});
        size_ += length;
        return true;
    }

    bool copy(std::int64_t from, std::int64_t length, std::int64_t to) {
        if (from < 0 || from > size_ || length < 0 || length > size_ - from) return false;
        if (to < 0 || to > size_) return false;
        edits_.push_back({to, length, from, std::nullopt});
        size_ += length;
        return true;
    }

    std::int64_t size() const { return size_; }

    std::optional<char> at(std::int64_t k) const {
        if (k < 0 || k >= size_) return std::nullopt;
        for (auto edit = edits_.rbegin(); edit != edits_.rend(); ++edit) {
            // k is a position after this edit. Work out where that character was before it.
            if (k < edit->to) continue;
            if (k >= edit->to + edit->length) {
                k -= edit->length;
            } else if (edit->typed) {
                return (*edit->typed)[static_cast<std::size_t>(k - edit->to)];
            } else {
                k = edit->from + (k - edit->to);
            }
        }
        return std::nullopt;  // never reached: every character was typed by some edit
    }

private:
    // Puts `length` new characters at `to`.
    struct Edit {
        std::int64_t to, length;
        std::int64_t from;                 // where a copy reads
        std::optional<std::string> typed;  // nothing if it's a copy
    };
    std::vector<Edit> edits_;
    std::int64_t size_ = 0;
};
