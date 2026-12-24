#pragma once
#include <cerrno>
#include <cstddef>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <sys/types.h>

class SendQueue {
public:
    explicit SendQueue(int fd) { (void)fd; }  // TODO

    bool send(std::string_view message) {
        (void)message;  // TODO
        return false;
    }

    bool flush() { return false; }                // TODO
    std::size_t pending() const { return 0; }     // TODO
};
