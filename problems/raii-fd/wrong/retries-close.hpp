#pragma once
#include <cerrno>
#include <unistd.h>
#include <utility>

class UniqueFd {
public:
    UniqueFd() noexcept = default;
    explicit UniqueFd(int fd) noexcept : fd_(fd < 0 ? kNone : fd) {}
    ~UniqueFd() { reset(); }

    // Declaring a move operation already deletes the copies, but saying so is clearer.
    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;

    UniqueFd(UniqueFd&& other) noexcept : fd_(other.release()) {}

    UniqueFd& operator=(UniqueFd&& other) noexcept {
        reset(other.release());  // on self-move, release() empties us and reset() puts the fd back
        return *this;
    }

    int get() const noexcept { return fd_; }
    explicit operator bool() const noexcept { return fd_ != kNone; }

    int release() noexcept { return std::exchange(fd_, kNone); }

    void reset(int fd = kNone) noexcept {
        if (fd < 0) fd = kNone;
        if (fd == fd_) return;
        const int old = std::exchange(fd_, fd);
        if (old != kNone)
            while (::close(old) == -1 && errno == EINTR) {}
    }

    void swap(UniqueFd& other) noexcept { std::swap(fd_, other.fd_); }

private:
    static constexpr int kNone = -1;
    int fd_ = kNone;
};
