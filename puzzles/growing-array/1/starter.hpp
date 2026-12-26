#pragma once
#include <cstddef>

template <class T>
class Array {
public:
    Array() = default;
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;

    void push_back(T value) { (void)value; }  // TODO

    T& operator[](std::size_t i) { return data_[i]; }  // TODO

    std::size_t size() const { return 0; }  // TODO

private:
    T* data_ = nullptr;
};
