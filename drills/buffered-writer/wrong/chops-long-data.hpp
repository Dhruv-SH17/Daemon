#pragma once
#include <cerrno>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string_view>
#include <sys/types.h>
#include <unistd.h>

class BufferedWriter {
public:
    BufferedWriter(int fd, std::size_t capacity) : fd_(fd), capacity_(capacity), buffer_(new char[capacity]) {}
    ~BufferedWriter() { flush(); }
    BufferedWriter(const BufferedWriter&) = delete;
    BufferedWriter& operator=(const BufferedWriter&) = delete;

    bool append(std::string_view data) {
        if (failed_) return false;
        if (data.size() > capacity_ - used_ && !flush()) return false;
        while (data.size() > capacity_) {
            if (!write_all(data.data(), capacity_)) return false;
            data.remove_prefix(capacity_);
        }
        if (!data.empty()) std::memcpy(buffer_.get() + used_, data.data(), data.size());
        used_ += data.size();
        return true;
    }

    bool flush() {
        if (failed_) return false;
        const std::size_t n = used_;
        used_ = 0;
        return write_all(buffer_.get(), n);
    }

private:
    bool write_all(const char* p, std::size_t n) {
        while (n > 0) {
            const ssize_t w = ::write(fd_, p, n);
            if (w < 0) {
                if (errno == EINTR) continue;
                failed_ = true;
                return false;
            }
            p += w;
            n -= static_cast<std::size_t>(w);
        }
        return true;
    }

    int fd_;
    std::size_t capacity_;
    std::size_t used_ = 0;
    bool failed_ = false;
    std::unique_ptr<char[]> buffer_;
};
