#pragma once
#include <cerrno>
#include <cstddef>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <sys/types.h>

class SendQueue {
public:
    explicit SendQueue(int fd) : fd_(fd) {}

    bool send(std::string_view message) {
        if (pending() == 0 && !write_some(message)) return false;  // the common case copies nothing
        waiting_.append(message);
        return true;
    }

    bool flush() {
        std::string_view rest = std::string_view(waiting_).substr(sent_);
        if (!write_some(rest)) return false;
        sent_ = waiting_.size() - rest.size();
        if (sent_ >= waiting_.size() / 2) {  // also covers an empty queue
            waiting_.erase(0, sent_);
            sent_ = 0;
        }
        return true;
    }

    std::size_t pending() const { return waiting_.size() - sent_; }

private:
    // Sends from the front of data until it's empty or the socket is full.
    bool write_some(std::string_view& data) {
        while (!data.empty()) {
            const ssize_t n = ::send(fd_, data.data(), data.size(), MSG_NOSIGNAL);
            if (n >= 0) data.remove_prefix(static_cast<std::size_t>(n));
            else if (errno == EAGAIN || errno == EWOULDBLOCK) return true;
            else if (errno != EINTR) return false;
        }
        return true;
    }

    int fd_;
    std::string waiting_;
    std::size_t sent_ = 0;  // bytes at the front of waiting_ that have gone
};
