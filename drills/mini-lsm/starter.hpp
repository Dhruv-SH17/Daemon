#pragma once
#include <cstddef>
#include <optional>
#include <string>

class MiniLsm {
public:
    explicit MiniLsm(std::size_t memtable_limit) {
        (void)memtable_limit;  // TODO
    }
    void put(const std::string& key, const std::string& value) {
        (void)key, (void)value;  // TODO
    }
    void erase(const std::string& key) {
        (void)key;  // TODO
    }
    std::optional<std::string> get(const std::string& key) const {
        (void)key;  // TODO
        return std::nullopt;
    }
    void compact() {}  // TODO

    std::size_t run_count() const { return 0; }    // TODO
    std::size_t run_entries() const { return 0; }  // TODO
};
