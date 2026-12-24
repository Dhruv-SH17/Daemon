#pragma once
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

class SymbolTable {
public:
    void add(std::string name, int id) { ids_.insert_or_assign(std::move(name), id); }

    std::optional<int> find(std::string_view name) const {
        const auto it = ids_.find(std::string(name));  // TODO: this allocates for long names
        if (it == ids_.end()) return std::nullopt;
        return it->second;
    }

    bool remove(std::string_view name) {
        return ids_.erase(std::string(name)) == 1;  // TODO: so does this
    }

private:
    std::unordered_map<std::string, int> ids_;
};
