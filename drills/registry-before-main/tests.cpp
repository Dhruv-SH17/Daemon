#include "solution.hpp"
#include "harness.hpp"

static int triple(int x) { return x * 3; }

// Lets the judge list the tests even if registering too early crashes.
static bool running_a_test() {
    char buf[256] = {};
    std::FILE* f = std::fopen("/proc/self/cmdline", "r");
    const std::size_t n = f ? std::fread(buf, 1, sizeof buf - 1, f) : 0;
    if (f) std::fclose(f);
    return std::string_view(buf, n).find("--run") != std::string_view::npos;
}

// init_priority makes this run before ordinary globals, like a file that happens to be initialised first.
struct Early {
    bool added = false;
    std::optional<int> answer;
    Early() {
        if (!running_a_test()) return;
        added = register_handler('E', triple);
        answer = dispatch('E', 5);
    }
};
__attribute__((init_priority(101))) Early g_early;

SAMPLE("registered before every other global") {
    CHECK(g_early.added);
    CHECK(g_early.answer == std::optional<int>(15));
    CHECK_EQ(handler_count(), 1);
    CHECK(dispatch('E', 7) == std::optional<int>(21));
}

SAMPLE("register and dispatch") {
    CHECK(register_handler('T', [](int x) { return x * 2; }));
    CHECK(dispatch('T', 21) == std::optional<int>(42));
    CHECK(!dispatch('Z', 1).has_value());
}

TEST("the first registration wins") {
    CHECK(register_handler('A', [](int) { return 1; }));
    CHECK(!register_handler('A', [](int) { return 2; }));
    CHECK(dispatch('A', 0) == std::optional<int>(1));
    CHECK(!register_handler('E', [](int) { return 0; }));
    CHECK(dispatch('E', 1) == std::optional<int>(3));
}

TEST("any char can be a type") {
    for (int c = 0; c < 256; ++c)
        if (c != 'E') CHECK(register_handler(static_cast<char>(c), [](int x) { return x; }));
    CHECK_EQ(handler_count(), 256);
    CHECK(dispatch(static_cast<char>(200), 9) == std::optional<int>(9));
}
