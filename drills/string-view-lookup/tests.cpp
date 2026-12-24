#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"

SAMPLE("finds part of a packet") {
    SymbolTable t;
    t.add("EURUSD", 1);
    std::string_view packet = "8=FIX|55=EURUSD|";
    CHECK(t.find(packet.substr(9, 6)) == std::optional<int>(1));
    CHECK(!t.find("GBPUSD").has_value());
    CHECK(!t.find("EURUSD|").has_value());
}

SAMPLE("long names don't allocate") {
    SymbolTable t;
    const std::string a = "NIFTY 27 MAR 2025 23500 CALL OPTION", b = "NIFTY 27 MAR 2025 23600 CALL OPTION";
    t.add(a, 1);
    const std::string_view va = a, vb = b;
    const auto before = jh::alloc_count();
    const auto hit = t.find(va);
    const auto miss = t.find(vb);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK(hit == std::optional<int>(1));
    CHECK(!miss.has_value());
}

TEST("remove doesn't allocate either") {
    SymbolTable t;
    const std::string a(60, 'a'), b(60, 'b');
    t.add(a, 1);
    const std::string_view va = a, vb = b;
    const auto before = jh::alloc_count();
    const bool no = t.remove(vb), yes = t.remove(va), again = t.remove(va);
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK(!no);
    CHECK(yes);
    CHECK(!again);
    CHECK(!t.find(a).has_value());
}

TEST("add replaces, and the table owns its names") {
    SymbolTable t;
    std::string name = "ES";
    t.add(name, 1);
    t.add(name, 2);
    name = "NQ";
    CHECK(t.find("ES") == std::optional<int>(2));
    CHECK(!t.find("NQ").has_value());
    t.add("", 5);
    CHECK(t.find("") == std::optional<int>(5));
}

TEST("many symbols") {
    SymbolTable t;
    for (int i = 0; i < 5000; ++i) t.add("SYM" + std::to_string(i), i);
    for (int i = 0; i < 5000; ++i) CHECK(t.find("SYM" + std::to_string(i)) == std::optional<int>(i));
    CHECK(!t.find("SYM5000").has_value());
}
