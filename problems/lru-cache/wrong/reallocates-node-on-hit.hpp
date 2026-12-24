#pragma once
#include <cstddef>
#include <list>
#include <optional>
#include <unordered_map>
#include <utility>

template <class Key, class Value>
class LruCache {
public:
    explicit LruCache(std::size_t capacity) : capacity_(capacity) { index_.reserve(capacity); }

    // The index holds iterators into this object's own list, so a member-wise copy would be wrong.
    LruCache(const LruCache&) = delete;
    LruCache& operator=(const LruCache&) = delete;

    const Value* get(const Key& key) {
        const auto it = index_.find(key);
        if (it == index_.end()) return nullptr;
        touch(it->second);
        return &entries_.front().second;
    }

    const Value* peek(const Key& key) const {
        const auto it = index_.find(key);
        return it == index_.end() ? nullptr : &it->second->second;
    }

    std::optional<Key> put(const Key& key, Value value) {
        if (const auto it = index_.find(key); it != index_.end()) {
            it->second->second = std::move(value);
            touch(it->second);
            return std::nullopt;
        }
        std::optional<Key> evicted;
        if (index_.size() == capacity_) {
            evicted = entries_.back().first;
            index_.erase(*evicted);
            entries_.pop_back();
        }
        entries_.emplace_front(key, std::move(value));
        index_.emplace(key, entries_.begin());
        return evicted;
    }

    bool erase(const Key& key) {
        const auto it = index_.find(key);
        if (it == index_.end()) return false;
        entries_.erase(it->second);
        index_.erase(it);
        return true;
    }

    std::size_t size() const { return index_.size(); }

private:
    using Entries = std::list<std::pair<const Key, Value>>;

    // Relinks the node at the front. Nothing is allocated, and iterators and pointers stay valid.
    void touch(typename Entries::iterator it) { 
        const Key key = it->first;
        entries_.emplace_front(key, std::move(it->second));
        entries_.erase(it);
        index_[key] = entries_.begin();
    }

    std::size_t capacity_;
    Entries entries_;  // most recently used first
    std::unordered_map<Key, typename Entries::iterator> index_;
};
