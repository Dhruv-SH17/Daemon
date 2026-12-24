#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <sys/mman.h>
#include <sys/syscall.h>

// Replaces write, to count the calls and to imitate partial writes, interruptions and errors.
static int g_fd = -1;
static long g_calls = 0;
static std::size_t g_most = ~std::size_t{0};  // the most that one call accepts
static bool g_interrupt = false;              // every other call fails with EINTR
static long g_fail_from = -1;                 // calls from this one on fail with EIO
extern "C" ssize_t write(int fd, const void* p, std::size_t n) {
    if (fd == g_fd) {
        ++g_calls;
        if (g_fail_from >= 0 && g_calls >= g_fail_from) return errno = EIO, -1;
        if (g_interrupt && g_calls % 2) return errno = EINTR, -1;
        n = std::min(n, g_most);
    }
    return ::syscall(SYS_write, fd, p, n);
}

struct File {
    int fd = ::memfd_create("out", MFD_CLOEXEC);
    File() { g_fd = fd; }
    ~File() { ::close(fd); }
    std::string contents() const {
        std::string s(static_cast<std::size_t>(::lseek(fd, 0, SEEK_END)), '\0');
        CHECK_EQ(::pread(fd, s.data(), s.size(), 0), static_cast<ssize_t>(s.size()));
        return s;
    }
};

SAMPLE("a thousand small writes, three system calls") {
    File f;
    BufferedWriter w(f.fd, 4096);
    std::string want;
    for (int i = 0; i < 1000; ++i) {
        CHECK(w.append("8=FIX.4.2|"));
        want += "8=FIX.4.2|";
    }
    CHECK_EQ(g_calls, 2L);
    CHECK(w.flush());
    CHECK_EQ(g_calls, 3L);
    CHECK(f.contents() == want);
}

TEST("the destructor flushes, and an empty flush is free") {
    File f;
    {
        BufferedWriter w(f.fd, 16);
        CHECK(w.flush());
        CHECK(w.append(""));
        CHECK_EQ(g_calls, 0L);
        w.append("tail");
        CHECK_EQ(f.contents(), std::string(""));
    }
    CHECK_EQ(f.contents(), std::string("tail"));
    CHECK_EQ(g_calls, 1L);
}

TEST("exactly full doesn't flush early") {
    File f;
    BufferedWriter w(f.fd, 8);
    w.append("12345");
    w.append("678");
    CHECK_EQ(g_calls, 0L);
    w.append("9");
    CHECK_EQ(f.contents(), std::string("12345678"));
    CHECK(w.flush());
    CHECK_EQ(f.contents(), std::string("123456789"));
}

TEST("long data is written in one piece, in order") {
    File f;
    BufferedWriter w(f.fd, 64);
    const std::string big(1'000'000, 'b');
    w.append("first ");
    CHECK(w.append(big));
    w.append(" last");
    CHECK_EQ(g_calls, 2L);
    CHECK(w.flush());
    CHECK(f.contents() == "first " + big + " last");
}

TEST("partial and interrupted writes") {
    File f;
    g_most = 7;
    g_interrupt = true;
    BufferedWriter w(f.fd, 50);
    std::string want;
    for (int i = 0; i < 300; ++i) {
        const std::string s = std::to_string(i * i) + (i % 40 ? "," : std::string(120, '-'));
        CHECK(w.append(s));
        want += s;
    }
    CHECK(w.flush());
    CHECK(f.contents() == want);
}

TEST("an error is remembered") {
    File f;
    g_fail_from = 2;
    {
        BufferedWriter w(f.fd, 4);
        CHECK(w.append("abcd"));
        CHECK(w.append("efgh"));   // call 1 works
        CHECK(!w.append("ijkl"));  // call 2 fails
        g_fail_from = -1;
        CHECK(!w.append("m"));
        CHECK(!w.flush());
    }
    CHECK_EQ(f.contents(), std::string("abcd"));
}
