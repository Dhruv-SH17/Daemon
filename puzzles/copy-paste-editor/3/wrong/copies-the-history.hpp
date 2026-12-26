#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Document {
public:
    bool insert(std::int64_t to, std::string_view text) {
        return add({to, static_cast<std::int64_t>(text.size()), typed, 0, std::string(text)});
    }

    bool copy(std::int64_t from, std::int64_t length, std::int64_t to) { return copy_from(current_, from, length, to); }

    bool copy_from(std::int64_t version, std::int64_t from, std::int64_t length, std::int64_t to) {
        if (!exists(version)) return false;
        if (from < 0 || from > size(version) || length < 0 || length > size(version) - from) return false;
        return add({to, length, version, from, {}});
    }

    std::int64_t version() const { return current_; }

    bool go_back(std::int64_t version) {
        if (!exists(version)) return false;
        current_ = version;
        return true;
    }

    std::int64_t size() const { return size(current_); }
    std::int64_t size(std::int64_t version) const { return exists(version) ? get(version).size : -1; }

    std::optional<char> at(std::int64_t k) const { return at(current_, k); }

    std::optional<char> at(std::int64_t version, std::int64_t k) const {
        if (!exists(version) || k < 0 || k >= size(version)) return std::nullopt;
        const std::vector<Edit>* edits = &get(version).edits;
        for (std::size_t i = edits->size(); i-- > 0;) {
            const Edit& e = (*edits)[i];
            if (k < e.to) continue;
            if (k >= e.to + e.length) {
                k -= e.length;
            } else if (e.source == typed) {
                return e.text[static_cast<std::size_t>(k - e.to)];
            } else {
                k = e.from + (k - e.to);
                edits = &get(e.source).edits;
                i = edits->size();
            }
        }
        return std::nullopt;
    }

private:
    static constexpr std::int64_t typed = -1;

    struct Edit {
        std::int64_t to, length;
        std::int64_t source, from;
        std::string text;
    };
    struct Version {
        std::vector<Edit> edits;  // all of them, from the empty document on
        std::int64_t size = 0;
    };

    bool exists(std::int64_t version) const { return version >= 0 && version < static_cast<std::int64_t>(versions_.size()); }
    const Version& get(std::int64_t version) const { return versions_[static_cast<std::size_t>(version)]; }

    bool add(Edit e) {
        if (e.to < 0 || e.to > size()) return false;
        Version next = get(current_);
        next.size += e.length;
        next.edits.push_back(std::move(e));
        versions_.push_back(std::move(next));
        current_ = static_cast<std::int64_t>(versions_.size()) - 1;
        return true;
    }

    std::vector<Version> versions_{Version{}};
    std::int64_t current_ = 0;
};
