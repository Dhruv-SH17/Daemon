#include "solution.hpp"
#include "harness.hpp"
#include <type_traits>

struct Note {  // writes to a log when it's destroyed
    std::string& log;
    std::string name;
    ~Note() { log += "~" + name + " "; }
};
static Job count(std::string& log, std::string name, int n) {
    for (int i = 1; i <= n; ++i) {
        log += name + std::to_string(i) + " ";
        co_await std::suspend_always{};
    }
}
static Job noted(std::string& log, std::string name, int n) {
    Note note{log, name};
    for (int i = 1; i <= n; ++i) {
        log += name + std::to_string(i) + " ";
        co_await std::suspend_always{};
    }
}

SAMPLE("takes turns") {
    std::string log;
    Scheduler s;
    s.spawn(count(log, "a", 2));
    s.spawn(count(log, "b", 3));
    s.run();
    CHECK_EQ(log, "a1 b1 a2 b2 b3 ");
}

SAMPLE("a limited number of turns") {
    std::string log;
    Scheduler s;
    s.spawn(count(log, "a", 2));
    s.spawn(count(log, "b", 2));
    CHECK_EQ(s.run(3), 3u);
    CHECK_EQ(log, "a1 b1 a2 ");
    CHECK_EQ(s.run(100), 3u);  // b2, then one turn for each to reach its end
    CHECK_EQ(log, "a1 b1 a2 b2 ");
    CHECK_EQ(s.run(100), 0u);
}

TEST("nothing to run") {
    Scheduler s;
    s.run();
    CHECK_EQ(s.run(5), 0u);
}

TEST("unfinished jobs are destroyed with the scheduler") {
    std::string log;
    {
        Scheduler s;
        s.spawn(noted(log, "a", 5));
        s.spawn(noted(log, "b", 5));
        s.spawn(noted(log, "c", 5));
        s.run(2);
    }
    CHECK_EQ(log.substr(0, 6), "a1 b1 ");
    CHECK_MSG((log.find("~a") != std::string::npos) && (log.find("~b") != std::string::npos) && !(log.find("~c") != std::string::npos), "a and b had started, so their local variables should be destroyed. c hadn't");
}

static Job with_parameter(std::string& log, Note note) {
    log += "x ";
    note.log += "y ";
    co_return;
}
TEST("a frame is freed as soon as its job finishes") {
    std::string log;
    Scheduler s;
    s.spawn(with_parameter(log, Note{log, "p"}));
    log.clear();
    s.spawn(count(log, "b", 1));
    s.run();
    CHECK_EQ(log, "x y ~p b1 ");
}

static Job parent(std::string& log, Scheduler& s) {
    log += "p1 ";
    s.spawn(count(log, "c", 2));
    co_await std::suspend_always{};
    log += "p2 ";
}
TEST("spawning from inside a job") {
    std::string log;
    Scheduler s;
    s.spawn(parent(log, s));
    s.spawn(count(log, "a", 2));
    s.run();
    CHECK_EQ(log, "p1 a1 c1 p2 a2 c2 ");
}

TEST("many jobs") {
    std::string log;
    Scheduler s;
    for (int i = 0; i < 1000; ++i) s.spawn(count(log, "", 3));
    CHECK_EQ(s.run(1'000'000), 4000u);
}

TEST("can't be copied") { CHECK(!std::is_copy_constructible_v<Scheduler>); }
