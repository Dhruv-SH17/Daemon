#include "solution.hpp"
#include "harness.hpp"
#include <deque>
#include <random>

using Program = std::vector<PipeOp>;

// A slow reference that moves instructions through the stages one cycle at a time.
static int simulate(const Program& p, bool fwd) {
    if (p.empty()) return 0;
    const int n = static_cast<int>(p.size());
    std::vector<int> stage(p.size(), 0);  // 0 not fetched, 1 IF, 2 ID, 3 EX, 4 MEM, 5 WB, 6 done
    int cycle = 0;
    while (stage.back() != 6) {
        ++cycle;
        for (int i = 0; i < n; ++i) {
            int& s = stage[static_cast<std::size_t>(i)];
            if (s == 6) continue;
            const int ahead = i ? stage[static_cast<std::size_t>(i - 1)] : 7;
            if (s != 5 && ahead == s + 1) continue;  // the next stage is still occupied
            if (s == 0 && ahead == 0) continue;
            if (s == 2) {  // may it enter EX now?
                bool ready = true;
                for (int j = i - 1; j >= 0 && ready; --j) {
                    const PipeOp& w = p[static_cast<std::size_t>(j)];
                    const PipeOp& r = p[static_cast<std::size_t>(i)];
                    if (w.dst == -1 || (w.dst != r.src1 && w.dst != r.src2)) continue;
                    // Stages of earlier instructions are already updated for this cycle.
                    const int needed = !fwd ? 6 : w.kind == Kind::Load ? 5 : 4;
                    ready = stage[static_cast<std::size_t>(j)] >= needed;
                }
                if (!ready) continue;
            }
            ++s;
        }
    }
    return cycle - 1;  // the last instruction leaves WB at the start of the cycle after its last
}

SAMPLE("a load, then a use") {
    const Program p{{Kind::Load, 1, 2, -1}, {Kind::Alu, 3, 1, 4}};
    CHECK_EQ(total_cycles(p, true), 7);
    CHECK_EQ(total_cycles(p, false), 8);
}

TEST("no dependencies, and no program") {
    CHECK_EQ(total_cycles(Program{}, true), 0);
    CHECK_EQ(total_cycles(Program{{Kind::Alu, 1, 2, 3}}, false), 5);
    Program p;
    for (int i = 0; i < 10; ++i) p.push_back({Kind::Alu, i, 20, 21});
    CHECK_EQ(total_cycles(p, true), 14);
    CHECK_EQ(total_cycles(p, false), 14);
}

TEST("ALU results") {
    const Program next{{Kind::Alu, 1, 2, 3}, {Kind::Alu, 4, 1, 1}};
    CHECK_EQ(total_cycles(next, true), 6);
    CHECK_EQ(total_cycles(next, false), 8);
}

TEST("a dependency two and three instructions back") {
    const PipeOp other{Kind::Alu, 9, 10, 11};
    Program p{{Kind::Load, 1, 2, -1}, other, {Kind::Alu, 4, 1, 5}};
    CHECK_EQ(total_cycles(p, true), 7);
    CHECK_EQ(total_cycles(p, false), 8);
    p.insert(p.begin() + 1, other);
    CHECK_EQ(total_cycles(p, false), 8);  // the write-back and the read share a cycle
}

TEST("a store needs its value") {
    const Program p{{Kind::Load, 1, 2, -1}, {Kind::Store, -1, 3, 1}};
    CHECK_EQ(total_cycles(p, true), 7);
}

TEST("random programs match a stage-by-stage simulation") {
    std::mt19937 rng(11);
    for (int round = 0; round < 3000; ++round) {
        Program p(rng() % 13);
        for (auto& op : p) {
            const auto reg = [&] { return static_cast<int>(rng() % 5) - 1; };
            op = {static_cast<Kind>(rng() % 3), reg(), reg(), reg()};
            if (op.kind == Kind::Store) op.dst = -1;
        }
        CHECK_EQ(total_cycles(p, true), simulate(p, true));
        CHECK_EQ(total_cycles(p, false), simulate(p, false));
    }
}
