#include "solution.hpp"
#include "harness.hpp"
#include <memory>

SAMPLE("apply_tuple") {
    std::tuple<int, double> order{100, 9.5};
    CHECK_EQ(apply_tuple([](int qty, double px) { return qty * px; }, order), 950.0);
}

SAMPLE("for_each_in changes the elements") {
    std::tuple<int, double> order{100, 9.5};
    for_each_in(order, [](auto& x) { x += 1; });
    CHECK_EQ(std::get<0>(order), 101);
    CHECK_EQ(std::get<1>(order), 10.5);
}

TEST("tuples of other sizes, and mixed types in order") {
    int runs = 0;
    apply_tuple([&](auto&&...) { ++runs; }, std::tuple<>{});
    CHECK_EQ(runs, 1);
    for_each_in(std::tuple<>{}, [&](auto&&) { ++runs; });
    CHECK_EQ(runs, 1);
    std::string log;
    for_each_in(std::tuple{1, std::string("two"), 'c'}, [&](const auto& x) { log += jh::show(x) + " "; });
    CHECK_EQ(log, std::string("1 two c "));
}

TEST("a returned reference is kept") {
    std::tuple<int> t{5};
    auto pick = [](auto&& x) -> decltype(auto) { return (x); };
    CHECK((std::is_same_v<decltype(apply_tuple(pick, t)), int&>));
}

TEST("rvalue tuples give up their elements") {
    std::tuple<std::string> t{std::string(100, 'x')};
    auto take = [](auto&& s) {
        std::string mine = std::forward<decltype(s)>(s);
        return mine.size();
    };
    std::size_t n = 0;
    apply_tuple([&](auto&& s) { n = take(std::forward<decltype(s)>(s)); }, t);
    CHECK_EQ(n, 100);
    CHECK_EQ(std::get<0>(t).size(), 100);
    apply_tuple([&](auto&& s) { n = take(std::forward<decltype(s)>(s)); }, std::move(t));
    CHECK_EQ(n, 100);
    CHECK_EQ(std::get<0>(t).size(), 0);
}

struct Probe {
    static inline int copies = 0;
    Probe() = default;
    Probe(const Probe&) { ++copies; }
};

TEST("no copies") {
    std::tuple<Probe, int> t;
    apply_tuple([](const auto&, const auto&) { return 0; }, t);
    for_each_in(t, [](const auto&) {});
    CHECK_EQ(Probe::copies, 0);
}
