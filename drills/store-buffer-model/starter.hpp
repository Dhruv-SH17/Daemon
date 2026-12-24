#pragma once
#include <deque>
#include <map>
#include <utility>

using Memory = std::map<char, int>;  // shared by all cores; a missing variable is 0

class Core {
public:
    explicit Core(Memory& shared) : memory_(shared) {}

    void store(char var, int value) {
        memory_[var] = value;  // TODO: a real core doesn't do this
    }

    int load(char var) const {
        (void)var;  // TODO
        return 0;
    }

    bool drain_one() {
        return false;  // TODO
    }

    void fence() {
        // TODO
    }

    int exchange(char var, int value) {
        (void)var, (void)value;  // TODO
        return 0;
    }

private:
    Memory& memory_;
};
