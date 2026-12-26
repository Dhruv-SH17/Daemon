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
        return add({current_, to, static_cast<std::int64_t>(text.size()), typed, 0, std::string(text), 0});
    }

    bool copy(std::int64_t from, std::int64_t length, std::int64_t to) { return copy_from(current_, from, length, to); }

    bool copy_from(std::int64_t version, std::int64_t from, std::int64_t length, std::int64_t to) {
        if (!exists(version)) return false;
        if (from < 0 || from > size(version) || length < 0 || length > size(version) - from) return false;
        return add({current_, to, length, version, from, {}, 0});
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
        while (true) {
            // k is a position in this version. Work out which earlier version it came from, and where it was there.
            const Version& v = get(version);
            if (k < v.to) {
                version = v.base;
            } else if (k >= v.to + v.length) {
                version = v.base;
                k -= v.length;
            } else if (v.source == typed) {
                return v.text[static_cast<std::size_t>(k - v.to)];
            } else {
                version = v.source;
                k = v.from + (k - v.to);
            }
        }
    }

private:
    static constexpr std::int64_t typed = -1;  // as a source: the new characters were typed

    // Made by putting `length` new characters into version `base`, at `to`.
    struct Version {
        std::int64_t base;
        std::int64_t to, length;
        std::int64_t source, from;  // the version that the new characters were copied from, and where they were in it
        std::string text;           // or the characters themselves, if they were typed
        std::int64_t size;
    };

    bool exists(std::int64_t version) const { return version >= 0 && version < static_cast<std::int64_t>(versions_.size()); }
    const Version& get(std::int64_t version) const { return versions_[static_cast<std::size_t>(version)]; }

    bool add(Version v) {
        if (v.to < 0 || v.to > size()) return false;
        v.size = size() + v.length;
        versions_.push_back(std::move(v));
        current_ = static_cast<std::int64_t>(versions_.size()) - 1;
        return true;
    }

    std::vector<Version> versions_{{0, 0, 0, typed, 0, {}, 0}};  // version 0 is empty, so no read ever reaches it
    std::int64_t current_ = 0;
};
