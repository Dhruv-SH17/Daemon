#pragma once
#include <vector>

enum class State { Modified, Exclusive, Shared, Invalid };

class MesiLine {
public:
    explicit MesiLine(int cores) { (void)cores; }  // TODO

    void read(int core) { (void)core; }   // TODO
    void write(int core) { (void)core; }  // TODO
    void evict(int core) { (void)core; }  // TODO

    State state(int core) const { (void)core; return State::Invalid; }  // TODO
    int writebacks() const { return 0; }     // TODO
    int invalidations() const { return 0; }  // TODO
};
