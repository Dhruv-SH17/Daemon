#include "solution.hpp"
#include "harness.hpp"

struct Reply { int status; std::string text; };

template <class F> static Reply call(F f, std::size_t size = 64) {
    std::vector<char> buffer(size, '#');  // the exact size, so that one byte too many is caught
    const int status = call_safely(f, buffer.data(), size);
    const auto zero = std::find(buffer.begin(), buffer.end(), '\0');
    CHECK_MSG(zero != buffer.end(), "the message has no terminating zero");
    return {status, std::string(buffer.begin(), zero)};
}
struct BadSymbol : std::invalid_argument { using std::invalid_argument::invalid_argument; };

SAMPLE("a long message is cut") {
    auto r = call([] { throw std::runtime_error("no such account"); }, 8);
    CHECK_EQ(r.status, kFailed);
    CHECK_EQ(r.text, "no such");
}
SAMPLE("success") {
    int calls = 0;
    auto r = call([&] { return ++calls; });
    CHECK_EQ(r.status, kOk);
    CHECK_EQ(r.text, "");
    CHECK_EQ(calls, 1);
}
TEST("each kind of exception") {
    CHECK_EQ(call([] { throw std::invalid_argument("bad qty"); }).status, kBadArgument);
    CHECK_EQ(call([] { throw BadSymbol("bad symbol"); }).status, kBadArgument);
    CHECK_EQ(call([] { throw BadSymbol("bad symbol"); }).text, "bad symbol");
    CHECK_EQ(call([] { throw std::bad_alloc(); }).status, kNoMemory);
    CHECK_EQ(call([] { throw std::bad_array_new_length(); }).status, kNoMemory);
    CHECK_EQ(call([] { throw std::out_of_range("x"); }).status, kFailed);
    CHECK_EQ(call([] { throw std::logic_error("x"); }).status, kFailed);
}
TEST("things that aren't a std::exception") {
    auto r = call([] { throw 42; });
    CHECK_EQ(r.status, kUnknown);
    CHECK_EQ(r.text, "unknown error");
    CHECK_EQ(call([] { throw "text"; }).status, kUnknown);
}
TEST("a message that exactly fits, and one byte less") {
    CHECK_EQ(call([] { throw std::runtime_error("abcd"); }, 5).text, "abcd");
    CHECK_EQ(call([] { throw std::runtime_error("abcd"); }, 4).text, "abc");
    CHECK_EQ(call([] { throw std::runtime_error("abcd"); }, 1).text, "");
}
TEST("no room for a message") {
    CHECK_EQ(call_safely([] { throw 1; }, nullptr, 0), kUnknown);
    CHECK_EQ(call_safely([] {}, nullptr, 0), kOk);
}
TEST("a percent sign in the message") {
    CHECK_EQ(call([] { throw std::runtime_error("100%s %n"); }).text, "100%s %n");
}
