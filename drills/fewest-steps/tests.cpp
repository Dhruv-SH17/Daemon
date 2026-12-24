#include "solution.hpp"
#include "harness.hpp"
#include <random>
using G = std::vector<std::string>;

SAMPLE("the example") { CHECK_EQ(fewest_steps(G{"..#", "#..", "..."}, {0, 0}, {2, 0}), 4); }

SAMPLE("already there, and no route") {
    CHECK_EQ(fewest_steps(G{"."}, {0, 0}, {0, 0}), 0);
    CHECK_EQ(fewest_steps(G{".#."}, {0, 0}, {0, 2}), -1);
}

TEST("grids that aren't square") {
    CHECK_EQ(fewest_steps(G{"....."}, {0, 4}, {0, 0}), 4);
    CHECK_EQ(fewest_steps(G{".", ".", "."}, {0, 0}, {2, 0}), 2);
}

TEST("random grids match repeated relaxation") {
    std::mt19937 rng(25);
    for (int round = 0; round < 1500; ++round) {
        const int rows = 1 + static_cast<int>(rng() % 6), cols = 1 + static_cast<int>(rng() % 6);
        G g(rows, std::string(cols, '.'));
        for (auto& r : g) for (char& c : r) if (rng() % 3 == 0) c = '#';
        const Pos a{static_cast<int>(rng() % rows), static_cast<int>(rng() % cols)}, b{static_cast<int>(rng() % rows), static_cast<int>(rng() % cols)};
        g[a.row][a.col] = g[b.row][b.col] = '.';
        std::vector<std::vector<int>> d(rows, std::vector<int>(cols, 999));
        d[a.row][a.col] = 0;
        for (int i = 0; i < rows * cols; ++i)
            for (int r = 0; r < rows; ++r)
                for (int c = 0; c < cols; ++c) {
                    if (g[r][c] == '#') continue;
                    if (r) d[r][c] = std::min(d[r][c], d[r - 1][c] + 1);
                    if (c) d[r][c] = std::min(d[r][c], d[r][c - 1] + 1);
                    if (r + 1 < rows) d[r][c] = std::min(d[r][c], d[r + 1][c] + 1);
                    if (c + 1 < cols) d[r][c] = std::min(d[r][c], d[r][c + 1] + 1);
                }
        const int want = d[b.row][b.col] >= 999 ? -1 : d[b.row][b.col];
        CHECK_MSG(fewest_steps(g, a, b) == want, "wrong for " + jh::show(g) + ": expected " + std::to_string(want));
    }
}

TEST("an open 1,000 x 1,000 floor") {
    CHECK_EQ(fewest_steps(G(1000, std::string(1000, '.')), {0, 0}, {999, 999}), 1998);
}
