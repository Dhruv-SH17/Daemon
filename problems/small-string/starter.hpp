#pragma once
#include <cstddef>
#include <string_view>

class SmallString {
public:
    SmallString() noexcept {
        // TODO
    }

    explicit SmallString(std::string_view s) {
        // TODO
        (void)s;
    }

    SmallString(const SmallString& other) {
        // TODO
        (void)other;
    }

    SmallString(SmallString&& other) noexcept {
        // TODO
        (void)other;
    }

    SmallString& operator=(const SmallString& other) {
        // TODO
        (void)other;
        return *this;
    }

    SmallString& operator=(SmallString&& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    ~SmallString() {
        // TODO
    }

    void push_back(char c) {
        // TODO
        (void)c;
    }

    // s may point into this string.
    void append(std::string_view s) {
        // TODO
        (void)s;
    }

    // Keeps the capacity.
    void clear() noexcept {
        // TODO
    }

    std::size_t size() const noexcept { return 0; }      // TODO
    std::size_t capacity() const noexcept { return 0; }  // TODO
    const char* c_str() const noexcept { return ""; }    // TODO

    char& operator[](std::size_t i) { return const_cast<char&>(c_str()[i]); }
    const char& operator[](std::size_t i) const { return c_str()[i]; }
    bool empty() const noexcept { return size() == 0; }
    std::string_view view() const noexcept { return {c_str(), size()}; }

    friend bool operator==(const SmallString& a, const SmallString& b) noexcept { return a.view() == b.view(); }

private:
    // TODO: storage, at most 32 bytes in total
};
