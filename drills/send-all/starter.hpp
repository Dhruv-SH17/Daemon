#pragma once
#include <cerrno>
#include <cstddef>
#include <span>
#include <sys/socket.h>
#include <sys/types.h>

// TODO: both functions have bugs.
inline bool send_all(int fd, std::span<const std::byte> data) {
    return ::send(fd, data.data(), data.size(), 0) >= 0;
}

inline bool receive_exactly(int fd, std::span<std::byte> out) {
    return ::recv(fd, out.data(), out.size(), 0) > 0;
}
