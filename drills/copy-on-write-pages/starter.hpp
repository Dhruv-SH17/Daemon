#pragma once
#include <vector>

class CowMemory {
public:
    explicit CowMemory(int pages) {
        (void)pages;  // TODO
    }
    int create() { return 0; }
    int fork(int pid) { return (void)pid, 0; }
    void exit(int pid) { (void)pid; }
    int read(int pid, int page) const { return (void)pid, (void)page, 0; }
    void write(int pid, int page, int value) { (void)pid, (void)page, (void)value; }
    int frames() const { return 0; }
    int copies() const { return 0; }
};
