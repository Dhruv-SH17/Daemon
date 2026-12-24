#include "solution.hpp"
#include "harness.hpp"

using Code = std::vector<Instr>;

SAMPLE("two loads, a multiply and an add") {
    const Code code{{4, {}}, {4, {}}, {3, {0, 1}}, {2, {2}}};
    CHECK_EQ(critical_path(code), 9);
    CHECK_EQ(min_cycles(code, 4), 9);
}

TEST("nothing to do, and one instruction") {
    CHECK_EQ(critical_path(Code{}), 0);
    CHECK_EQ(min_cycles(Code{}, 4), 0);
    CHECK_EQ(critical_path(Code{{5, {}}}), 5);
}

TEST("independent instructions overlap") {
    const Code code(10, Instr{3, {}});
    CHECK_EQ(critical_path(code), 3);
    CHECK_EQ(min_cycles(code, 4), 3);
    CHECK_EQ(min_cycles(code, 3), 4);   // 10 instructions, 3 at a time
    CHECK_EQ(min_cycles(code, 1), 10);
}

TEST("the slowest path need not be the last one") {
    CHECK_EQ(critical_path(Code{{20, {}}, {1, {}}, {1, {1}}}), 20);
    CHECK_EQ(critical_path(Code{{20, {}}, {1, {}}, {5, {0}}, {1, {1}}}), 25);
}

TEST("one total or four: the same work, a shorter chain") {
    Code one, four;
    for (int i = 0; i < 16; ++i) one.push_back({3, i ? std::vector<int>{i - 1} : std::vector<int>{}});
    for (int i = 0; i < 16; ++i) four.push_back({3, i >= 4 ? std::vector<int>{i - 4} : std::vector<int>{}});
    CHECK_EQ(critical_path(one), 48);
    CHECK_EQ(critical_path(four), 12);
}

TEST("a diamond with repeated and unordered dependencies") {
    CHECK_EQ(critical_path(Code{{2, {}}, {7, {0}}, {1, {0}}, {3, {2, 1, 1}}}), 12);
}
