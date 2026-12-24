#include "solution.hpp"
#include "harness.hpp"

using S = std::string;

SAMPLE("add, find and name") {
    SymbolTable t;
    CHECK_EQ(t.add("AAPL"), 0);
    CHECK_EQ(t.add("MSFT"), 1);
    CHECK_EQ(t.add("AAPL"), 0);
    CHECK_EQ(t.size(), 2);
    CHECK_EQ(S(t.name(1)), S("MSFT"));
    CHECK(t.name(2) == nullptr);
    CHECK(t.name(-1) == nullptr);
    CHECK_EQ(t.find("MSFT"), 1);
    CHECK_EQ(t.find("TSLA"), -1);
}

TEST("an empty table") {
    SymbolTable t;
    CHECK_EQ(t.size(), 0);
    CHECK(t.name(0) == nullptr);
    CHECK_EQ(t.find("X"), -1);
}

TEST("the caller's buffer can be reused, and the name can be empty") {
    SymbolTable t;
    char buffer[8] = "ONE";
    t.add(buffer);
    std::strcpy(buffer, "TWO");
    t.add(buffer);
    CHECK_EQ(t.add(""), 2);
    CHECK_EQ(S(t.name(0)), S("ONE"));
    CHECK_EQ(S(t.name(1)), S("TWO"));
    CHECK_EQ(t.find(""), 2);
}

TEST("names stay valid while the table grows") {
    SymbolTable t;
    std::vector<const char*> names;
    for (int i = 0; i < 300; ++i) {
        CHECK_EQ(t.add(("S" + std::to_string(i)).c_str()), i);
        names.push_back(t.name(i));
    }
    for (int i = 0; i < 300; ++i) CHECK_EQ(S(names[static_cast<std::size_t>(i)]), "S" + std::to_string(i));
}

TEST("copies are independent") {
    SymbolTable a;
    a.add("AAPL");
    a.add("MSFT");
    SymbolTable b(a);
    b.add("TSLA");
    CHECK_EQ(a.size(), 2);
    CHECK_EQ(b.size(), 3);
    SymbolTable c;
    c.add("OLD");
    c = b;
    const SymbolTable& self = c;
    c = self;
    CHECK_EQ(c.size(), 3);
    CHECK_EQ(S(c.name(2)), S("TSLA"));
    CHECK_EQ(c.find("OLD"), -1);
}

TEST("a copy outlives the original") {
    auto* a = new SymbolTable;
    a->add("AAPL");
    SymbolTable b(*a);
    delete a;
    CHECK_EQ(S(b.name(0)), S("AAPL"));
}
