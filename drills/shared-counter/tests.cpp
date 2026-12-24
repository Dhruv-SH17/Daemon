#include "solution.hpp"
#include "harness.hpp"
#include <fstream>
#include <sys/mman.h>
#include <sys/wait.h>

static void reap_all() {
    int status;
    while (::wait(&status) > 0) CHECK_MSG(WIFEXITED(status) && WEXITSTATUS(status) == 0, "a child process failed");
}

SAMPLE("the parent sees the child's update") {
    SharedCounter c;
    CHECK_EQ(c.value(), 0u);
    if (::fork() == 0) {
        c.add(5);
        ::_exit(0);
    }
    reap_all();
    CHECK_EQ(c.value(), 5u);
}

TEST("a child sees the parent's later update") {
    SharedCounter c;
    if (::fork() == 0) {
        for (int i = 0; i < 2000 && c.value() != 3; ++i) ::usleep(1000);
        ::_exit(c.value() == 3 ? 0 : 1);
    }
    c.add(3);
    reap_all();
}

TEST("no update is lost between six processes") {
    SharedCounter c, ready;
    for (int p = 0; p < 6; ++p) {
        if (::fork() == 0) {
            ready.add(1);
            while (ready.value() < 6) {}
            for (int i = 0; i < 200'000; ++i) c.add(1);
            ::_exit(0);
        }
    }
    reap_all();
    CHECK_EQ(c.value(), 1'200'000u);
}

TEST("two counters are independent") {
    SharedCounter a, b;
    a.add(1);
    b.add(1'000'000'000'000);
    CHECK_EQ(a.value(), 1u);
    CHECK_EQ(b.value(), 1'000'000'000'000u);
}

static long mappings() {
    std::ifstream in("/proc/self/maps");
    long n = 0;
    for (std::string line; std::getline(in, line);) ++n;
    return n;
}

TEST("the destructor unmaps") {
    { SharedCounter warm; }
    const long before = mappings();
    for (int i = 0; i < 300; ++i) SharedCounter c;
    CHECK_MSG(mappings() < before + 100, "300 counters were destroyed, but their mappings remain");
}
