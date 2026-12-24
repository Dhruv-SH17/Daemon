#pragma once
#include <algorithm>
#include <cstddef>
#include <list>
#include <optional>
#include <utility>

// BUG: correct order, but every lookup is O(n).
template <class Key, class Value>
class LruCache {
public:
    explicit LruCache(std::size_t capacity) : capacity_(capacity) {}
    LruCache(const LruCache&) = delete;
    LruCache& operator=(const LruCache&) = delete;

    const Value* get(const Key& key) {
        const auto it = find(key);
        if (it == entries_.end()) return nullptr;
        entries_.splice(entries_.begin(), entries_, it);
        return &it->second;
    }
    const Value* peek(const Key& key) const {
        for (const auto& e : entries_)
            if (e.first == key) return &e.second;
        return nullptr;
    }
    std::optional<Key> put(const Key& key, Value value) {
        if (const auto it = find(key); it != entries_.end()) {
            it->second = std::move(value);
            entries_.splice(entries_.begin(), entries_, it);
            return std::nullopt;
        }
        std::optional<Key> evicted;
        if (entries_.size() == capacity_) {
            evicted = entries_.back().first;
            entries_.pop_back();
        }
        entries_.emplace_front(key, std::move(value));
        return evicted;
    }
    bool erase(const Key& key) {
        const auto it = find(key);
        if (it == entries_.end()) return false;
        entries_.erase(it);
        return true;
    }
    std::size_t size() const { return entries_.size(); }

private:
    auto find(const Key& key) {
        return std::find_if(entries_.begin(), entries_.end(), [&](const auto& e) { return e.first == key; });
    }
    std::size_t capacity_;
    std::list<std::pair<const Key, Value>> entries_;
};
