#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <stdexcept>

struct Note {  // writes to a log when it's destroyed
    std::string& log;
    ~Note() { log += '~'; }
};

static Stepper three_parts(std::string& log) {
    Note note{log};
    log += 'a';
    co_await std::suspend_always{};
    log += 'b';
    co_await std::suspend_always{};
    log += 'c';
}

SAMPLE("runs one part at a time") {
    std::string log;
    Stepper s = three_parts(log);
    CHECK_EQ(log, "");
    CHECK_EQ(s.step(), true);
    CHECK_EQ(log, "a");
    CHECK_EQ(s.step(), true);
    CHECK_EQ(log, "ab");
    CHECK_EQ(s.step(), false);
    CHECK_EQ(log, "abc~");
}

SAMPLE("nothing happens after the end") {
    std::string log;
    Stepper s = three_parts(log);
    while (s.step()) {}
    CHECK_EQ(s.step(), false);
    CHECK_EQ(s.step(), false);
    CHECK_EQ(log, "abc~");
}

TEST("destroyed halfway through") {
    std::string log;
    {
        Stepper s = three_parts(log);
        s.step();
    }
    CHECK_EQ(log, "a~");
}

TEST("destroyed before it starts") {
    std::string log;
    { Stepper s = three_parts(log); }
    CHECK_EQ(log, "");
}

static Stepper fails(std::shared_ptr<int> held) {
    co_await std::suspend_always{};
    throw std::runtime_error("feed lost, use count " + std::to_string(held.use_count()));
}

TEST("an exception comes out of step") {
    Stepper s = fails(std::make_shared<int>(1));
    CHECK_EQ(s.step(), true);
    bool caught = false;
    try {
        s.step();
    } catch (const std::runtime_error& e) {
        caught = std::string(e.what()).starts_with("feed lost");
    }
    CHECK_MSG(caught, "step should throw what the coroutine threw");
    CHECK_EQ(s.step(), false);
}

TEST("moving hands over the coroutine") {
    std::string log;
    Stepper a = three_parts(log);
    a.step();
    Stepper b = std::move(a);
    CHECK_EQ(a.step(), false);
    CHECK_EQ(log, "a");
    CHECK_EQ(b.step(), true);
    CHECK_EQ(log, "ab");
}

TEST("can't be copied or assigned") {
    CHECK(!std::is_copy_constructible_v<Stepper>);
    CHECK(!std::is_copy_assignable_v<Stepper>);
    CHECK(!std::is_move_assignable_v<Stepper>);
}
