#include "solution.hpp"
#include "harness.hpp"
#include <stdexcept>

using Failures = std::vector<Failure>;

std::string text(const Failures& all) {
    std::string s;
    for (const Failure& f : all) s += "[" + f.test + ": " + f.message + "]";
    return s;
}

SAMPLE("the example") {
    Runner r;
    r.add("parse", [](Checks& c) {
        c.expect(false, "price");
        c.require(false, "size");
        c.expect(false, "never reached");
    });
    CHECK_EQ(text(r.run()), std::string("[parse: price][parse: size]"));
}

SAMPLE("passing checks record nothing") {
    Runner r;
    int reached = 0;
    r.add("a", [&](Checks& c) {
        c.expect(true, "x");
        c.require(true, "y");
        ++reached;
    });
    CHECK_EQ(text(r.run()), std::string(""));
    CHECK_EQ(reached, 1);
}

TEST("later tests run after a failed require") {
    Runner r;
    r.add("a", [](Checks& c) { c.require(false, "x"); });
    r.add("b", [](Checks& c) { c.expect(false, "y"); });
    CHECK_EQ(text(r.run()), std::string("[a: x][b: y]"));
}

void helper(Checks& c) { c.require(false, "in a helper"); }

TEST("require leaves a helper function, and destructors run") {
    Runner r;
    bool reached = false, cleaned = false;
    r.add("a", [&](Checks& c) {
        struct Guard {
            bool& flag;
            ~Guard() { flag = true; }
        } guard{cleaned};
        helper(c);
        reached = true;
    });
    CHECK_EQ(text(r.run()), std::string("[a: in a helper]"));
    CHECK(!reached);
    CHECK(cleaned);
}

TEST("exceptions are recorded, and later tests run") {
    Runner r;
    r.add("a", [](Checks& c) {
        c.expect(false, "before");
        throw std::runtime_error("no feed");
    });
    r.add("b", [](Checks&) { throw 7; });
    r.add("c", [](Checks& c) { c.expect(false, "z"); });
    CHECK_EQ(text(r.run()), std::string("[a: before][a: threw: no feed][b: threw][c: z]"));
}

TEST("a second run starts from an empty list") {
    Runner r;
    r.add("a", [](Checks& c) { c.expect(false, "x"); });
    r.run();
    CHECK_EQ(text(r.run()), std::string("[a: x]"));
}

TEST("no tests") { CHECK(Runner().run().empty()); }
