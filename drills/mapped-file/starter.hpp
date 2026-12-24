#pragma once
#include <string>
#include <string_view>
#include <utility>

class MappedFile {
public:
    explicit MappedFile(const std::string& path) {
        (void)path;  // TODO
    }
    ~MappedFile() {
        // TODO
    }
    MappedFile(MappedFile&& other) noexcept {
        (void)other;  // TODO
    }
    MappedFile& operator=(MappedFile&& other) noexcept {
        (void)other;  // TODO
        return *this;
    }
    MappedFile(const MappedFile&) = delete;
    MappedFile& operator=(const MappedFile&) = delete;

    std::string_view bytes() const { return {data_, size_}; }

private:
    const char* data_ = nullptr;
    std::size_t size_ = 0;
};
