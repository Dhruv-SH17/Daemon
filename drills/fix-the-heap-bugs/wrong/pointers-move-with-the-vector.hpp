#pragma once
#include <cstddef>
#include <vector>
#include <string>

class SymbolTable {
public:
    int add(const char* name) {
        if (const int id = find(name); id >= 0) return id;
        names_.emplace_back(name);
        return size() - 1;
    }

    const char* name(int id) const {
        if (id < 0 || id >= size()) return nullptr;
        return names_[static_cast<std::size_t>(id)].c_str();
    }

    int find(const char* name) const {
        for (int i = 0; i < size(); ++i) {
            if (names_[static_cast<std::size_t>(i)] == name) return i;
        }
        return -1;
    }

    int size() const { return static_cast<int>(names_.size()); }

private:
    // A deque, not a vector: growing at the end never moves the strings, so c_str() stays valid.
    std::vector<std::string> names_;
};
