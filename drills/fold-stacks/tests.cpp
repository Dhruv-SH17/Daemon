#include "solution.hpp"
#include "harness.hpp"

namespace {
std::string text(const std::vector<std::string>& samples) {
    std::string s;
    for (const auto& [name, c] : costs(samples)) s += name + ":" + std::to_string(c.self) + "/" + std::to_string(c.total) + " ";
    return s;
}
}  // namespace

SAMPLE("three samples") {
    CHECK_EQ(text({"main;parse", "main;parse", "main;send;copy"}), std::string("copy:1/1 main:0/3 parse:2/2 send:0/1 "));
}

TEST("nothing sampled") { CHECK_EQ(text({}), std::string()); }

TEST("a stack of one") { CHECK_EQ(text({"main", "main", "main;f"}), std::string("f:1/1 main:2/3 ")); }

TEST("recursion counts once per sample") {
    CHECK_EQ(text({"main;walk;walk;walk", "main;walk;visit;walk", "main;walk;visit"}), std::string("main:0/3 visit:1/2 walk:2/3 "));
}

TEST("one function under two callers") {
    CHECK_EQ(text({"main;a;copy", "main;b;copy", "main;b"}), std::string("a:0/1 b:1/2 copy:2/2 main:0/3 "));
}

TEST("names that contain each other") {
    CHECK_EQ(text({"on_send;send", "send;on_send"}), std::string("on_send:1/2 send:1/2 "));
}
