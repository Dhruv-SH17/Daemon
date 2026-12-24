#include "solution.hpp"
#include "harness.hpp"
#include <arpa/inet.h>
#include <csignal>
#include <fcntl.h>
#include <sys/resource.h>
#include <sys/time.h>

using namespace std::chrono_literals;

struct Bound {  // a socket bound to a free loopback port
    int fd;
    sockaddr_in address{};
    Bound() : fd(::socket(AF_INET, SOCK_STREAM, 0)) {
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        socklen_t len = sizeof address;
        CHECK_EQ(::bind(fd, reinterpret_cast<sockaddr*>(&address), len), 0);
        CHECK_EQ(::getsockname(fd, reinterpret_cast<sockaddr*>(&address), &len), 0);
    }
    ~Bound() { ::close(fd); }
};
// Linux ignores new connections once the queue of unaccepted ones is full, which looks like a dead host.
struct Silent : Bound {
    std::vector<int> fillers;
    Silent() {
        CHECK_EQ(::listen(fd, 0), 0);
        for (int i = 0; i < 4; ++i) {
            const int c = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
            (void)::connect(c, reinterpret_cast<const sockaddr*>(&address), sizeof address);
            fillers.push_back(c);
            ::usleep(5000);
        }
    }
    ~Silent() { for (int c : fillers) ::close(c); }
};
static int lowest_free_fd() {
    const int fd = ::dup(0);
    ::close(fd);
    return fd;
}
static double ms_since(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
}

SAMPLE("a successful connection carries data") {
    Bound server;
    CHECK_EQ(::listen(server.fd, 8), 0);
    const int fd = connect_with_timeout(server.address, 1000ms);
    CHECK(fd >= 0);
    CHECK_MSG(::fcntl(fd, F_GETFL) & O_NONBLOCK, "the socket should be non-blocking");
    const int peer = ::accept(server.fd, nullptr, nullptr);
    CHECK_EQ(::send(fd, "hi", 2, 0), 2);
    char in[2];
    CHECK_EQ(::recv(peer, in, 2, MSG_WAITALL), 2);
    ::close(fd);
    ::close(peer);
}

SAMPLE("a closed port is refused") {
    Bound closed;  // bound, but not listening
    errno = 0;
    CHECK_EQ(connect_with_timeout(closed.address, 1000ms), -1);
    CHECK_EQ(errno, ECONNREFUSED);
}

TEST("nothing answers") {
    Silent s;
    const auto start = std::chrono::steady_clock::now();
    errno = 0;
    const int fd = connect_with_timeout(s.address, 200ms);
    const int error = errno;
    const double took = ms_since(start);
    CHECK_EQ(fd, -1);
    CHECK_EQ(error, ETIMEDOUT);
    CHECK_MSG(took >= 190, "gave up too early, after " + std::to_string(took) + " ms");
    CHECK_MSG(took < 900, "waited too long: " + std::to_string(took) + " ms");
}

TEST("signals neither break nor extend the wait") {
    Silent s;
    struct sigaction sa {};
    sa.sa_handler = [](int) {};
    ::sigaction(SIGALRM, &sa, nullptr);
    itimerval t{{0, 20000}, {0, 20000}};
    ::setitimer(ITIMER_REAL, &t, nullptr);
    const auto start = std::chrono::steady_clock::now();
    const int fd = connect_with_timeout(s.address, 200ms);
    const int error = errno;
    const double took = ms_since(start);
    t = {};
    ::setitimer(ITIMER_REAL, &t, nullptr);
    CHECK_EQ(fd, -1);
    CHECK_EQ(error, ETIMEDOUT);
    CHECK_MSG(took >= 190, "gave up too early, after " + std::to_string(took) + " ms");
    CHECK_MSG(took < 900, "waited too long: " + std::to_string(took) + " ms");
}

TEST("failures leak no descriptors") {
    Bound closed;
    Silent s;
    const int before = lowest_free_fd();
    for (int i = 0; i < 5; ++i) {
        CHECK_EQ(connect_with_timeout(closed.address, 100ms), -1);
        CHECK_EQ(connect_with_timeout(s.address, 5ms), -1);
    }
    CHECK_EQ(lowest_free_fd(), before);
}

TEST("waiting doesn't use the CPU") {
    Silent s;
    auto cpu_ms = [] {
        rusage u{};
        ::getrusage(RUSAGE_SELF, &u);
        return (u.ru_utime.tv_sec + u.ru_stime.tv_sec) * 1000.0 + (u.ru_utime.tv_usec + u.ru_stime.tv_usec) / 1000.0;
    };
    const double before = cpu_ms();
    CHECK_EQ(connect_with_timeout(s.address, 400ms), -1);
    CHECK_MSG(cpu_ms() - before < 200, "used " + std::to_string(cpu_ms() - before) + " ms of CPU time");
}
