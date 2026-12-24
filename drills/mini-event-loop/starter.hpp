#pragma once
#include <functional>
#include <sys/epoll.h>
#include <unistd.h>

class EventLoop {
public:
    EventLoop() {
        // TODO
    }
    ~EventLoop() {
        // TODO
    }
    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    bool add(int fd, std::function<void()> on_readable) {
        (void)fd, (void)on_readable;  // TODO
        return false;
    }
    bool remove(int fd) {
        (void)fd;  // TODO
        return false;
    }
    int run_once(int timeout_ms) {
        (void)timeout_ms;  // TODO
        return 0;
    }
};
