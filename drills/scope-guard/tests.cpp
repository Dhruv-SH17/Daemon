#include "solution.hpp"
#include "harness.hpp"
#include <stdexcept>

SAMPLE("runs when the scope ends") {
    int runs = 0;
    {
        ScopeGuard g([&] { ++runs; });
        CHECK_EQ(runs, 0);
    }
    CHECK_EQ(runs, 1);
}

SAMPLE("dismiss cancels it") {
    int runs = 0;
    {
        ScopeGuard g([&] { ++runs; });
        g.dismiss();
    }
    CHECK_EQ(runs, 0);
}

TEST("runs while an exception unwinds the stack") {
    int runs = 0;
    try {
        ScopeGuard g([&] { ++runs; });
        throw std::runtime_error("refused");
    } catch (const std::runtime_error&) {
        CHECK_EQ(runs, 1);
    }
    CHECK_EQ(runs, 1);
}

TEST("guards run in reverse order of construction") {
    std::string order;
    {
        ScopeGuard a([&] { order += 'a'; });
        ScopeGuard b([&] { order += 'b'; });
        ScopeGuard c([&] { order += 'c'; });
    }
    CHECK_EQ(order, std::string("cba"));
}

TEST("a move hands over the duty") {
    int runs = 0;
    {
        ScopeGuard a([&] { ++runs; });
        {
            ScopeGuard b(std::move(a));
        }
        CHECK_EQ(runs, 1);
    }
    CHECK_EQ(runs, 1);
}

TEST("moving a dismissed guard keeps it dismissed") {
    int runs = 0;
    {
        ScopeGuard a([&] { ++runs; });
        a.dismiss();
        ScopeGuard b(std::move(a));
    }
    CHECK_EQ(runs, 0);
}

TEST("can't be copied or assigned") {
    auto f = [] {};
    using G = ScopeGuard<decltype(f)>;
    CHECK(!std::is_copy_constructible_v<G>);
    CHECK(!std::is_copy_assignable_v<G>);
    CHECK(!std::is_move_assignable_v<G>);
}
