#pragma once
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <system_error>
#include <unistd.h>

inline void replace_file(const std::string& path, std::string_view contents) {
    std::string temp = path + ".XXXXXX";
    int fd = ::mkostemp(temp.data(), O_CLOEXEC);
    if (fd < 0) throw std::system_error(errno, std::generic_category(), path);

    const auto fail = [&] {
        const int error = errno;
        if (fd >= 0) ::close(fd);
        ::unlink(temp.c_str());
        throw std::system_error(error, std::generic_category(), path);
    };

    while (!contents.empty()) {
        const ssize_t n = ::write(fd, contents.data(), contents.size());
        if (n < 0) {
            if (errno == EINTR) continue;
            fail();
        }
        contents.remove_prefix(static_cast<std::size_t>(n));
    }
    if (::fsync(fd) != 0) fail();  // the data must be on disk before the name points to it
    const int closed = ::close(fd);
    fd = -1;
    if (closed != 0) fail();
    if (::rename(temp.c_str(), path.c_str()) != 0) fail();

    // The rename is a change to the directory, so that has to reach the disk too.
    const std::size_t slash = path.rfind('/');
    const std::string dir = slash == std::string::npos ? "." : path.substr(0, slash + 1);
    const int dir_fd = ::open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir_fd < 0) throw std::system_error(errno, std::generic_category(), dir);
    const int synced = ::fsync(dir_fd);
    const int error = errno;
    ::close(dir_fd);
    if (synced != 0) throw std::system_error(error, std::generic_category(), dir);
}
