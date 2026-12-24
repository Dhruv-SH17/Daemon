#pragma once
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string_view>

class SmallString {
    static constexpr std::size_t kInline = 15;

public:
    SmallString() noexcept : data_(local_) {}

    // The delegated constructor has finished, so the destructor runs if append throws.
    explicit SmallString(std::string_view s) : SmallString() { append(s); }

    SmallString(const SmallString& other) : SmallString(other.view()) {}

    SmallString(SmallString&& other) noexcept : SmallString() { take(other); }

    SmallString& operator=(const SmallString& other) {
        if (this == &other) return *this;
        if (other.size_ <= capacity()) {
            std::memcpy(data_, other.data_, other.size_ + 1);
            size_ = other.size_;
        } else {
            SmallString copy(other);  // may throw, and *this is still intact
            free_heap();
            take(copy);
        }
        return *this;
    }

    SmallString& operator=(SmallString&& other) noexcept {
        if (this == &other) return *this;
        free_heap();
        take(other);
        return *this;
    }

    ~SmallString() { free_heap(); }

    void push_back(char c) { append({&c, 1}); }

    void append(std::string_view s) {
        if (s.empty()) return;  // s.data() may be null, which memcpy doesn't allow
        const std::size_t n = size_ + s.size();
        if (n > capacity() || is_inline()) {  // BUG: never uses the inline buffer
            const std::size_t cap = std::max(n, capacity() * 2);
            char* fresh = new char[cap + 1];
            std::memcpy(fresh, data_, size_);
            // s may point into the old characters, so copy it before letting go of them.
            std::memcpy(fresh + size_, s.data(), s.size());
            free_heap();
            data_ = fresh;
            heap_capacity_ = cap;  // overwrites local_
        } else {
            std::memcpy(data_ + size_, s.data(), s.size());
        }
        size_ = n;
        data_[n] = '\0';
    }

    void clear() noexcept {
        size_ = 0;
        data_[0] = '\0';
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    std::size_t capacity() const noexcept { return is_inline() ? kInline : heap_capacity_; }
    const char* c_str() const noexcept { return data_; }
    std::string_view view() const noexcept { return {data_, size_}; }
    char& operator[](std::size_t i) { return data_[i]; }
    const char& operator[](std::size_t i) const { return data_[i]; }

    friend bool operator==(const SmallString& a, const SmallString& b) noexcept { return a.view() == b.view(); }

private:
    bool is_inline() const noexcept { return data_ == local_; }

    void free_heap() noexcept {
        if (!is_inline()) delete[] data_;
    }

    // Takes other's value and leaves it empty. Any heap buffer of ours must already be freed.
    void take(SmallString& other) noexcept {
        if (other.is_inline()) {
            data_ = local_;  // our own buffer, not other's
            std::memcpy(local_, other.local_, sizeof local_);
        } else {
            data_ = other.data_;
            heap_capacity_ = other.heap_capacity_;
        }
        size_ = other.size_;
        other.data_ = other.local_;
        other.clear();
    }

    char* data_;  // points to local_ or to the heap
    std::size_t size_ = 0;
    union {
        char local_[kInline + 1] = {};
        std::size_t heap_capacity_;
    };
};
