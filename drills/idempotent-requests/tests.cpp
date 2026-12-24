#include "solution.hpp"
#include "harness.hpp"

namespace {
std::string send(AccountService& s, std::uint32_t client, std::uint64_t id, std::int64_t amount) {
    const Response r = s.withdraw({client, id, amount});
    static const char* names[] = {"Ok", "Insufficient", "Mismatch", "Expired"};
    return std::string(names[static_cast<int>(r.status)]) + " " + std::to_string(r.balance);
}
}  // namespace

using S = std::string;

SAMPLE("a retry changes nothing") {
    AccountService s(100, 10);
    CHECK_EQ(send(s, 1, 1, 60), S("Ok 40"));
    CHECK_EQ(send(s, 1, 2, 60), S("Insufficient 40"));
    CHECK_EQ(send(s, 1, 1, 60), S("Ok 40"));
    CHECK_EQ(send(s, 2, 1, 30), S("Ok 10"));
    CHECK_EQ(s.balance(), 10);
}

TEST("a retry gets the original balance") {
    AccountService s(100, 10);
    send(s, 1, 1, 10);
    send(s, 1, 2, 20);
    CHECK_EQ(send(s, 1, 1, 10), S("Ok 90"));
    CHECK_EQ(s.balance(), 70);
}

TEST("a refusal is remembered, even for a client whose other requests succeed") {
    AccountService s(100, 3);
    CHECK_EQ(send(s, 7, 1, 500), S("Insufficient 100"));
    CHECK_EQ(send(s, 7, 2, 1), S("Ok 99"));
    CHECK_EQ(send(s, 7, 3, 1), S("Ok 98"));
    CHECK_EQ(send(s, 7, 1, 500), S("Insufficient 100"));
}

TEST("the same id with another amount") {
    AccountService s(100, 10);
    send(s, 1, 1, 10);
    CHECK_EQ(send(s, 1, 1, 11), S("Mismatch 90"));
    CHECK_EQ(send(s, 1, 1, 10), S("Ok 90"));
}

TEST("forgotten ids expire") {
    AccountService s(1000, 2);
    for (std::uint64_t id = 1; id <= 4; ++id) send(s, 1, id, 100);
    CHECK_EQ(s.balance(), 600);
    CHECK_EQ(send(s, 1, 1, 100), S("Expired 600"));
    CHECK_EQ(send(s, 1, 2, 100), S("Expired 600"));
    CHECK_EQ(send(s, 1, 3, 100), S("Ok 700"));
    CHECK_EQ(send(s, 1, 4, 100), S("Ok 600"));
    CHECK_EQ(send(s, 2, 1, 100), S("Ok 500"));
    CHECK_EQ(s.balance(), 500);
}

TEST("late requests are new, until something above them is forgotten") {
    AccountService s(1000, 2);
    send(s, 1, 5, 1);
    CHECK_EQ(send(s, 1, 3, 1), S("Ok 998"));
    CHECK_EQ(send(s, 1, 0, 1), S("Ok 997"));   // remembered, then forgotten at once
    CHECK_EQ(send(s, 1, 0, 1), S("Expired 997"));
    CHECK_EQ(send(s, 1, 4, 1), S("Ok 996"));   // forgets 3
    CHECK_EQ(send(s, 1, 3, 1), S("Expired 996"));
    CHECK_EQ(send(s, 1, 2, 1), S("Expired 996"));
    CHECK_EQ(send(s, 1, 5, 1), S("Ok 999"));
}

TEST("the exact balance can be withdrawn") {
    AccountService s(50, 1);
    CHECK_EQ(send(s, 1, 1, 50), S("Ok 0"));
    CHECK_EQ(send(s, 1, 2, 1), S("Insufficient 0"));
}
