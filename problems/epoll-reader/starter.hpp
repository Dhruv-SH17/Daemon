#pragma once
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <span>
#include <sys/epoll.h>
#include <unistd.h>

enum class CloseReason { eof, truncated, oversized, error };

class FrameReader {
public:
    explicit FrameReader(std::size_t max_frame) {
        // TODO: create the epoll descriptor
        (void)max_frame;
    }

    ~FrameReader() {
        // TODO: close everything the reader owns
    }

    FrameReader(const FrameReader&) = delete;
    FrameReader& operator=(const FrameReader&) = delete;

    // Makes fd non-blocking and watches it with EPOLLET. Takes ownership if it returns true.
    bool add(int fd) {
        // TODO
        (void)fd;
        return false;
    }

    // Waits once, then drains each ready descriptor. Returns how many were ready.
    // Calls handler.on_frame(int fd, std::span<const std::byte> payload)
    //   and handler.on_close(int fd, CloseReason reason).
    template <class Handler>
    std::size_t poll_once(int timeout_ms, Handler& handler) {
        // TODO
        (void)timeout_ms;
        (void)handler;
        return 0;
    }
};
