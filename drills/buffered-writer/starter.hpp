#pragma once
#include <cstddef>
#include <string_view>
#include <unistd.h>

class BufferedWriter {
public:
    BufferedWriter(int fd, std::size_t capacity) : fd_(fd) {
        (void)capacity;  // TODO
    }
    ~BufferedWriter() {
        // TODO
    }
    BufferedWriter(const BufferedWriter&) = delete;
    BufferedWriter& operator=(const BufferedWriter&) = delete;

    bool append(std::string_view data) {
        // TODO: this makes one system call each time, and ignores partial writes
        return ::write(fd_, data.data(), data.size()) >= 0;
    }
    bool flush() { return true; }

private:
    int fd_;
};
