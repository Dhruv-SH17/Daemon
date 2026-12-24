#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

struct WriteBatch {
    void put(std::string key, std::string value) {
        (void)key, (void)value;  // TODO
    }
    void erase(std::string key) {
        (void)key;  // TODO
    }
};

template <class Storage>
class KvStore {
public:
    explicit KvStore(Storage& storage) : storage_(storage) {}  // TODO: recover

    std::optional<std::string> get(const std::string& key) const {
        (void)key;  // TODO
        return std::nullopt;
    }
    std::size_t size() const {
        return 0;  // TODO
    }

    void put(const std::string& key, const std::string& value) {
        (void)key, (void)value;  // TODO
    }
    void erase(const std::string& key) {
        (void)key;  // TODO
    }
    void commit(const WriteBatch& batch) {
        (void)batch;  // TODO
    }
    void checkpoint() {}  // TODO

private:
    Storage& storage_;
};
