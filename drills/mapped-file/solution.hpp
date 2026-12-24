#pragma once
#include <cerrno>
#include <cstddef>
#include <fcntl.h>
#include <string>
#include <string_view>
#include <sys/mman.h>
#include <sys/stat.h>
#include <system_error>
#include <unistd.h>
#include <utility>

class MappedFile {
public:
    explicit MappedFile(const std::string& path) {
        const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
        if (fd < 0) throw std::system_error(errno, std::generic_category(), path);
        struct stat st {};
        int error = ::fstat(fd, &st) == 0 ? 0 : errno;
        if (error == 0 && st.st_size > 0) {  // mmap refuses a length of 0
            const auto size = static_cast<std::size_t>(st.st_size);
            void* p = ::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
            if (p == MAP_FAILED) {
                error = errno;
            } else {
                data_ = static_cast<const char*>(p);
                size_ = size;
            }
        }
        ::close(fd);  // the mapping has its own reference to the file
        if (error != 0) throw std::system_error(error, std::generic_category(), path);
    }
    ~MappedFile() {
        if (data_) ::munmap(const_cast<char*>(data_), size_);
    }

    MappedFile(MappedFile&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)), size_(std::exchange(other.size_, 0)) {}
    MappedFile& operator=(MappedFile&& other) noexcept {
        MappedFile taken(std::move(other));  // also makes self-assignment safe
        std::swap(data_, taken.data_);
        std::swap(size_, taken.size_);
        return *this;
    }
    MappedFile(const MappedFile&) = delete;
    MappedFile& operator=(const MappedFile&) = delete;

    std::string_view bytes() const { return {data_, size_}; }

private:
    const char* data_ = nullptr;
    std::size_t size_ = 0;
};
