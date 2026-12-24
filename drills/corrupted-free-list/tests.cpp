#include "solution.hpp"
#include "harness.hpp"
#include <memory>
namespace {
// Nodes 0 to n - 1 in one block. The last one points at `back`, or at nothing if back is -1.
std::unique_ptr<Node[]> make(int n, int back = -1) {
    auto v = std::make_unique<Node[]>(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) v[i] = {i, i + 1 < n ? &v[i + 1] : back < 0 ? nullptr : &v[back]};
    return v;
}
}  // namespace

SAMPLE("the example") {
    auto v = make(4, 1);
    CHECK_MSG(loop_start(&v[0]) == &v[1], "expected node 1");
}

SAMPLE("no loop") {
    auto v = make(3);
    CHECK(loop_start(&v[0]) == nullptr);
    CHECK(loop_start(nullptr) == nullptr);
}

TEST("every length and loop position up to 30") {
    for (int n = 1; n <= 30; ++n)
        for (int back = -1; back < n; ++back) {
            auto v = make(n, back);
            CHECK_MSG(loop_start(&v[0]) == (back < 0 ? nullptr : &v[back]),
                      "wrong for " + std::to_string(n) + " nodes with the last pointing to " + std::to_string(back));
            for (int i = 0; i < n; ++i) CHECK_MSG(v[i].id == i, "the list was modified");
        }
}

TEST("1,000,000 nodes") {
    auto v = make(1'000'000, 700'000);
    CHECK(loop_start(&v[0]) == &v[700'000]);
}
