#include "solution.hpp"
#include "harness.hpp"

struct Expect {
    std::string first;  // the first check that failed
    void operator()(bool ok, std::string_view what = "") {
        if (!ok && first.empty()) first = what.empty() ? "a check without a name" : what;
    }
};

// The first check that rejects this version, or nothing if they all pass.
template <class Version> std::string verdict() {
    Expect expect;
    try {
        check_sender<Version>(expect);
    } catch (...) {
        if (expect.first.empty()) return "an exception escaped from your checks";
    }
    return expect.first;
}
template <class Version> void accepts() {
    const std::string why = verdict<Version>();
    CHECK_MSG(why.empty(), "your checks reject a correct version. The first to fail: " + why);
}
template <class Version> void catches(const char* hint) {
    CHECK_MSG(!verdict<Version>().empty(), std::string("your checks accept this broken version. Think about ") + hint);
}

struct Base {
    Gateway& gateway;
    int max;
    Base(Gateway& g, int m) : gateway(g), max(m) {}
};

struct CorrectA : Base {
    using Base::Base;
    bool submit(int id) {
        for (int i = 0; i < max; ++i) {
            const Reply r = gateway.send(id);
            if (r != Reply::busy) return r == Reply::accepted;
        }
        return false;
    }
};
struct CorrectB : Base {
    using Base::Base;
    bool submit(int id) {
        int left = max;
        Reply r;
        do r = gateway.send(id);
        while (r == Reply::busy && --left > 0);
        return r == Reply::accepted;
    }
};
struct V1 : Base {  // retries a rejection
    using Base::Base;
    bool submit(int id) {
        for (int i = 0; i < max; ++i) if (gateway.send(id) == Reply::accepted) return true;
        return false;
    }
};
struct V2 : Base {  // one attempt too many
    using Base::Base;
    bool submit(int id) {
        for (int i = 0; i <= max; ++i) {
            const Reply r = gateway.send(id);
            if (r != Reply::busy) return r == Reply::accepted;
        }
        return false;
    }
};
struct V3 : Base {  // running out counts as success
    using Base::Base;
    bool submit(int id) {
        for (int i = 0; i < max; ++i) {
            const Reply r = gateway.send(id);
            if (r != Reply::busy) return r == Reply::accepted;
        }
        return true;
    }
};
struct V4 : Base {  // attempts are shared by all orders
    using Base::Base;
    int used = 0;
    bool submit(int id) {
        do {
            const Reply r = gateway.send(id);
            if (r != Reply::busy) return r == Reply::accepted;
        } while (++used < max);
        return false;
    }
};
struct V5 : Base {  // a retry gets a new id
    using Base::Base;
    bool submit(int id) {
        for (int i = 0; i < max; ++i) {
            const Reply r = gateway.send(id + i);
            if (r != Reply::busy) return r == Reply::accepted;
        }
        return false;
    }
};
struct V6 : Base {  // one attempt too few, unless there's only one
    using Base::Base;
    bool submit(int id) {
        int i = 0;
        do {
            const Reply r = gateway.send(id);
            if (r != Reply::busy) return r == Reply::accepted;
        } while (++i < max - 1);
        return false;
    }
};
struct V7 : Base {  // only a rejection of the first attempt is final
    using Base::Base;
    bool submit(int id) {
        for (int i = 0; i < max; ++i) {
            const Reply r = gateway.send(id);
            if (r == Reply::accepted) return true;
            if (r == Reply::rejected && i == 0) return false;
        }
        return false;
    }
};

SAMPLE("accepts a correct version") { accepts<CorrectA>(); }
SAMPLE("catches version 1") { catches<V1>("the replies that aren't busy"); }
TEST("accepts another correct version") { accepts<CorrectB>(); }
TEST("catches version 2") { catches<V2>("how many times it sends"); }
TEST("catches version 3") { catches<V3>("what it returns when the exchange never stops being busy"); }
TEST("catches version 4") { catches<V4>("using one sender for several orders"); }
TEST("catches version 5") { catches<V5>("what is sent, not only how often"); }
TEST("catches version 6") { catches<V6>("success on different attempts"); }
TEST("catches version 7") { catches<V7>("different replies to the same order"); }
