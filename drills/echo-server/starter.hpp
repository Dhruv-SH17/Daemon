#pragma once
#include <arpa/inet.h>
#include <cstdint>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

inline int listen_on_loopback(std::uint16_t& port) {
    (void)port;  // TODO
    return -1;
}

inline void serve_one(int listener) {
    (void)listener;  // TODO
}
