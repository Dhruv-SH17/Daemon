#pragma once
#include <cstddef>
#include <sys/types.h>
#include <unistd.h>

inline ssize_t read_exactly(int fd, void* buffer, std::size_t n) {
    return ::read(fd, buffer, n);  // TODO
}
