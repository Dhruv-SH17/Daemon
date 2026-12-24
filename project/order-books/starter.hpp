#pragma once
#include "types.hpp"
#include <cstddef>
#include <vector>

class Books {
public:
    explicit Books(std::size_t instruments) : books_(instruments) {}

    // Each returns true if the strategy should look at the instrument again.
    bool on(const AddOrder& m) {
        // TODO
        (void)m;
        return false;
    }
    bool on(const Execute& m) {
        // TODO
        (void)m;
        return false;
    }
    bool on(const Reduce& m) {
        // TODO
        (void)m;
        return false;
    }
    bool on(const Delete& m) {
        // TODO
        (void)m;
        return false;
    }
    bool on(const RefreshBegin& m) {
        // TODO
        (void)m;
        return false;
    }
    bool on(const RefreshEnd& m) {
        // TODO
        (void)m;
        return false;
    }

    // Packets were lost, so no book can be trusted.
    void invalidate() {
        // TODO
    }

    bool valid(Instrument i) const {
        // TODO
        (void)i;
        return true;
    }
    const Bbo& bbo(Instrument i) const { return books_[i].best; }
    std::size_t orders() const {
        // TODO
        return 0;
    }

private:
    struct Book {
        Bbo best;
        // TODO
    };
    std::vector<Book> books_;
};
