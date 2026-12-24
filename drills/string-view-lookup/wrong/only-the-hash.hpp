#pragma once
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

class SymbolTable {
    struct Hash {
        using is_transparent = void;  // enables find() with any type this accepts
        std::size_t operator()(std::string_view s) const noexcept { return std::hash<std::string_view>{}(s); }
    };

public:
    void add(std::string name, int id) { ids_.insert_or_assign(std::move(name), id); }

    std::optional<int> find(std::string_view name) const {
        const auto it = ids_.find(std::string(name));
        if (it == ids_.end()) return std::nullopt;
        return it->second;
    }

    bool remove(std::string_view name) {
        const auto it = ids_.find(std::string(name));  // erase(key) only accepts other key types from C++23
        if (it == ids_.end()) return false;
        ids_.erase(it);
        return true;
    }

private:
    std::unordered_map<std::string, int, Hash> ids_;  // equal_to<> is transparent too
};
