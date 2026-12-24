#include "solution.hpp"
#include "harness.hpp"
#include <cstddef>
#include <stdexcept>

template <class T, std::size_t N>
struct Raw {
    alignas(T) std::byte bytes[N * sizeof(T)];
    Raw() { std::memset(bytes, 0xAB, sizeof bytes); }  // looks nothing like a valid object
    T* ptr() { return reinterpret_cast<T*>(bytes); }
};

struct Tracked {
    static inline int live = 0;
    static inline int copies_left = -1;
    int value;
    explicit Tracked(int v) : value(v) { ++live; }
    Tracked(const Tracked& o) : value(o.value) {
        if (copies_left == 0) throw std::runtime_error("copy failed");
        if (copies_left > 0) --copies_left;
        ++live;
    }
    Tracked& operator=(const Tracked&) = delete;
    ~Tracked() { --live; }
};

SAMPLE("copies strings into raw memory") {
    const std::string from[2] = {"bid", "ask"};
    Raw<std::string, 2> raw;
    std::string* end = copy_to_raw(from, from + 2, raw.ptr());
    CHECK(end == raw.ptr() + 2);
    CHECK_EQ(raw.ptr()[0], std::string("bid"));
    CHECK_EQ(raw.ptr()[1], std::string("ask"));
    end_lifetimes(raw.ptr(), end);
}

SAMPLE("undoes its work when a copy throws") {
    {
        const Tracked from[4] = {Tracked(1), Tracked(2), Tracked(3), Tracked(4)};
        Raw<Tracked, 4> raw;
        Tracked::copies_left = 2;
        CHECK_THROWS_AS(copy_to_raw(from, from + 4, raw.ptr()), std::runtime_error);
        CHECK_EQ(Tracked::live, 4);
        CHECK_EQ(from[3].value, 4);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST("long strings neither leak nor share memory") {
    std::string from[3] = {std::string(100, 'a'), std::string(200, 'b'), ""};
    Raw<std::string, 3> raw;
    std::string* end = copy_to_raw(from, from + 3, raw.ptr());
    from[0][0] = 'z';
    CHECK_EQ(raw.ptr()[0], std::string(100, 'a'));
    CHECK_EQ(raw.ptr()[1], std::string(200, 'b'));
    end_lifetimes(raw.ptr(), end);
}

TEST("the first copy throws") {
    const Tracked from[1] = {Tracked(1)};
    Raw<Tracked, 1> raw;
    Tracked::copies_left = 0;
    CHECK_THROWS_AS(copy_to_raw(from, from + 1, raw.ptr()), std::runtime_error);
    CHECK_EQ(Tracked::live, 1);
}

TEST("an empty range does nothing") {
    const Tracked from[1] = {Tracked(1)};
    Raw<Tracked, 1> raw;
    CHECK(copy_to_raw(from, from, raw.ptr()) == raw.ptr());
    end_lifetimes(raw.ptr(), raw.ptr());
    CHECK_EQ(Tracked::live, 1);
}
