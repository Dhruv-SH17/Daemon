#pragma once
#include <cerrno>
#include <chrono>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

inline int connect_with_timeout(const sockaddr_in& address, std::chrono::milliseconds timeout) {
    (void)address, (void)timeout;  // TODO
    return -1;
}
