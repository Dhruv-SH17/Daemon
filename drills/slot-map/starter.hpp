#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

struct Handle { std::uint32_t index = 0; std::uint32_t generation = 0; };

template <class T>
class SlotMap {
public:
    Handle insert(T value) {
        values_.push_back(std::move(value));  // TODO
        return {};
    }

    T* get(Handle h) {
        (void)h;  // TODO
        return nullptr;
    }

    bool erase(Handle h) {
        (void)h;  // TODO
        return false;
    }

    std::span<T> values() { return values_; }
    std::size_t size() const { return values_.size(); }

private:
    std::vector<T> values_;
};
