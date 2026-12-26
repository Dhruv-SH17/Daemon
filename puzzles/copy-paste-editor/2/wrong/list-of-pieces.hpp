#pragma once
#include <algorithm>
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
        const Piece piece{static_cast<std::int64_t>(typed_.size()), static_cast<std::int64_t>(text.size())};
        typed_ += text;
        put(to, {piece});
        return true;
    }

    bool copy(std::int64_t from, std::int64_t length, std::int64_t to) {
        if (from < 0 || from > size_ || length < 0 || length > size_ - from) return false;
        if (to < 0 || to > size_) return false;
        std::vector<Piece> range;
        std::int64_t start = 0;
        for (const Piece& p : pieces_) {
            const std::int64_t first = std::max(from, start), last = std::min(from + length, start + p.length);
            if (first < last) range.push_back({p.start + (first - start), last - first});
            start += p.length;
        }
        put(to, range);
        return true;
    }

    std::int64_t size() const { return size_; }

    std::optional<char> at(std::int64_t k) const {
        if (k < 0) return std::nullopt;
        for (const Piece& p : pieces_) {
            if (k < p.length) return typed_[static_cast<std::size_t>(p.start + k)];
            k -= p.length;
        }
        return std::nullopt;
    }

private:
    struct Piece {
        std::int64_t start, length;  // a range of typed_
    };

    void put(std::int64_t to, const std::vector<Piece>& range) {
        std::size_t i = 0;
        for (; i < pieces_.size() && to >= pieces_[i].length; ++i) to -= pieces_[i].length;
        if (to > 0) {  // split the piece in two
            const Piece p = pieces_[i];
            pieces_[i].length = to;
            ++i;
            pieces_.insert(pieces_.begin() + static_cast<std::ptrdiff_t>(i), {p.start + to, p.length - to});
        }
        pieces_.insert(pieces_.begin() + static_cast<std::ptrdiff_t>(i), range.begin(), range.end());
        for (const Piece& p : range) size_ += p.length;
    }

    std::string typed_;
    std::vector<Piece> pieces_;
    std::int64_t size_ = 0;
};
