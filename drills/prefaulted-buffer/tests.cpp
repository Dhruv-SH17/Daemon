#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <cstdint>
#include <sys/resource.h>

static long minor_faults() {
    rusage u{};
    ::getrusage(RUSAGE_THREAD, &u);
    return u.ru_minflt;
}

// Not instrumented, so the sanitizer's own shadow memory doesn't add page faults.
__attribute__((no_sanitize("address", "undefined"), noinline)) static void write_all_pages(std::byte* p, std::size_t n) {
    for (std::size_t i = 0; i < n; i += 4096) static_cast<volatile std::byte*>(p)[i] = std::byte{7};
    static_cast<volatile std::byte*>(p)[n - 1] = std::byte{7};
}

static long faults_while_writing(PrefaultedBuffer& b) {
    minor_faults();
    const long before = minor_faults();
    write_all_pages(b.data(), b.size());
    return minor_faults() - before;
}

SAMPLE("16 MiB is ready to write") {
    PrefaultedBuffer b(16 << 20);
    CHECK_EQ(b.size(), std::size_t{16 << 20});
    const long f = faults_while_writing(b);
    CHECK_MSG(f < 20, std::to_string(f) + " page faults while writing 4096 pages, expected none");
}

TEST("page-aligned and filled with zeros") {
    PrefaultedBuffer b(100'000);
    CHECK_EQ(reinterpret_cast<std::uintptr_t>(b.data()) % 4096, 0u);
    for (std::size_t i = 0; i < b.size(); ++i) CHECK(b.data()[i] == std::byte{0});
}

TEST("a partial last page is ready too") {
    long f = 0;  // over many buffers, so that one stray fault from the test's own code doesn't matter
    for (int i = 0; i < 200; ++i) {
        PrefaultedBuffer b(3 * 4096 + 1);
        CHECK_EQ(b.size(), std::size_t{3 * 4096 + 1});
        f += faults_while_writing(b);
    }
    CHECK_MSG(f < 50, std::to_string(f) + " page faults while writing 200 small buffers, expected none");
}

TEST("one byte works") {
    PrefaultedBuffer b(1);
    b.data()[0] = std::byte{9};
    CHECK(b.data()[0] == std::byte{9});
}

TEST("the destructor unmaps the memory") {
    void* p;
    {
        PrefaultedBuffer b(1 << 20);
        p = b.data();
    }
    unsigned char v[256];
    errno = 0;
    CHECK_MSG(::mincore(p, 1 << 20, v) == -1 && errno == ENOMEM, "the pages are still mapped after destruction");
}

TEST("an impossible size throws bad_alloc") { CHECK_THROWS_AS(PrefaultedBuffer(std::size_t{1} << 60), std::bad_alloc); }
