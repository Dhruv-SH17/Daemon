#pragma once
#include <cstddef>
#include <optional>

template <class Key, class Value>
class LruCache {
public:
    explicit LruCache(std::size_t capacity) {
        // TODO
        (void)capacity;
    }

    // Returns the value, or nullptr if the key is absent. Refreshes the entry.
    const Value* get(const Key& key) {
        // TODO
        (void)key;
        return nullptr;
    }

    // Like get, but doesn't refresh the entry.
    const Value* peek(const Key& key) const {
        // TODO
        (void)key;
        return nullptr;
    }

    // Inserts or overwrites, and refreshes the entry. Returns the key it evicted, if any.
    std::optional<Key> put(const Key& key, Value value) {
        // TODO
        (void)key;
        (void)value;
        return std::nullopt;
    }

    // Returns true if the key was present.
    bool erase(const Key& key) {
        // TODO
        (void)key;
        return false;
    }

    std::size_t size() const {
        // TODO
        return 0;
    }

private:
    // TODO: storage
};
