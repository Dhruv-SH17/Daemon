#pragma once
#include <cerrno>
#include <cstdint>
#include <sys/eventfd.h>
#include <system_error>
#include <unistd.h>

class Notifier {
public:
    Notifier() : fd_(::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC | EFD_SEMAPHORE)) {
        if (fd_ < 0) throw std::system_error(errno, std::generic_category(), "eventfd");
    }
    ~Notifier() { ::close(fd_); }
    Notifier(const Notifier&) = delete;
    Notifier& operator=(const Notifier&) = delete;

    int fd() const { return fd_; }

    void notify() {
        const std::uint64_t one = 1;
        // This could only fail if the counter were full, and then the loop is due to wake anyway.
        [[maybe_unused]] const auto n = ::write(fd_, &one, sizeof one);
    }

    bool consume() {
        std::uint64_t count;
        return ::read(fd_, &count, sizeof count) == sizeof count;
    }

private:
    int fd_;
};
