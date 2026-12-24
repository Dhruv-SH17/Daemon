#pragma once
#include <cerrno>
#include <cstddef>
#include <sys/types.h>
#include <unistd.h>

inline ssize_t read_exactly(int fd, void* buffer, std::size_t n) {
    char* out = static_cast<char*>(buffer);
    std::size_t done = 0;
    while (done < n) {
        const ssize_t r = ::read(fd, out + done, n - done);
        if (r > 0) {
            done += static_cast<std::size_t>(r);
        } else if (r == 0) {
            break;  // end of file
        } else if (errno != EINTR) {
            return -1;
        }
    }
    return static_cast<ssize_t>(done);
}
