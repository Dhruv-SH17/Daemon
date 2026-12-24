#pragma once
#include <cerrno>
#include <cstddef>
#include <span>
#include <sys/socket.h>
#include <sys/types.h>

inline bool send_all(int fd, std::span<const std::byte> data) {
    while (!data.empty()) {
        const ssize_t n = ::send(fd, data.data(), data.size(), MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        data = data.subspan(static_cast<std::size_t>(n));
    }
    return true;
}

inline bool receive_exactly(int fd, std::span<std::byte> out) {
    while (!out.empty()) {
        const ssize_t n = ::recv(fd, out.data(), out.size(), 0);
        if (n == 0) return false;  // the peer closed the connection
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        out = out.subspan(static_cast<std::size_t>(n));
    }
    return true;
}
