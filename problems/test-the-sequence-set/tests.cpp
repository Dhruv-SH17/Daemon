#include "solution.hpp"
#include "harness.hpp"
#include <map>

using u64 = std::uint64_t;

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
        check_sequence_set<Version>(expect);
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

// A map from the first number of each range to the last. `Mistake` is 0 for the correct version.
template <int Mistake> class Ranges {
public:
    void add(u64 first, u64 last) {
        if (Mistake == 8) first = static_cast<std::uint32_t>(first), last = std::max<u64>(first, static_cast<std::uint32_t>(last));
        if (Mistake == 4) total_ += last - first + 1;
        auto it = map_.upper_bound(first);
        if (it != map_.begin()) {
            const auto before = std::prev(it);
            const u64 reach = before->second + (Mistake == 1 || Mistake == 7 ? 0 : 1);
            if (reach >= first) {
                first = before->first;
                if (Mistake != 2) last = std::max(last, before->second);
                it = map_.erase(before);
            }
        }
        while (it != map_.end() && it->first <= last + (Mistake == 1 ? 0 : 1)) {
            last = std::max(last, it->second);
            it = map_.erase(it);
            if (Mistake == 3) break;
        }
        map_[first] = last;
        if (Mistake == 6 && map_.size() > 64) map_.erase(map_.begin());
    }
    bool contains(u64 seq) {
        if (Mistake == 9 && has_miss_ && miss_ == seq) return false;
        const auto it = map_.upper_bound(seq);
        const bool found = it != map_.begin() && seq <= std::prev(it)->second;
        if (!found) has_miss_ = true, miss_ = seq;
        return found;
    }
    u64 count() {
        if (Mistake == 4) return total_;
        u64 n = 0;
        for (const auto& [a, b] : map_) n += b - a + 1;
        return n;
    }
    std::size_t ranges() { return map_.size(); }
    u64 first_missing(u64 from) {
        if (Mistake == 5 && !map_.empty() && from >= map_.begin()->first) return std::max(from, map_.begin()->second + 1);
        const auto it = map_.upper_bound(from);
        if (it == map_.begin()) return from;
        return std::max(from, std::prev(it)->second + 1);
    }

private:
    std::map<u64, u64> map_;
    u64 total_ = 0, miss_ = 0;
    bool has_miss_ = false;
};

// Correct, and built differently: a sorted vector of ranges that don't include their end.
class Sorted {
public:
    void add(u64 first, u64 last) {
        u64 end = last + 1;
        const auto a = std::lower_bound(v_.begin(), v_.end(), first, [](const Range& r, u64 x) { return r.end < x; });
        const auto b = std::upper_bound(a, v_.end(), end, [](u64 x, const Range& r) { return x < r.begin; });
        if (a != b) first = std::min(first, a->begin), end = std::max(end, std::prev(b)->end);
        v_.insert(v_.erase(a, b), Range{first, end});
    }
    bool contains(u64 seq) { return first_missing(seq) != seq; }
    u64 count() {
        u64 n = 0;
        for (const Range& r : v_) n += r.end - r.begin;
        return n;
    }
    std::size_t ranges() { return v_.size(); }
    u64 first_missing(u64 from) {
        const auto it = std::upper_bound(v_.begin(), v_.end(), from, [](u64 x, const Range& r) { return x < r.end; });
        return it != v_.end() && it->begin <= from ? it->end : from;
    }

private:
    struct Range { u64 begin, end; };
    std::vector<Range> v_;
};

SAMPLE("accepts a correct version") { accepts<Ranges<0>>(); }
SAMPLE("catches version 1") { catches<Ranges<1>>("ranges that touch without overlapping"); }
TEST("accepts another correct version") { accepts<Sorted>(); }
TEST("catches version 2") { catches<Ranges<2>>("adding numbers that are already there"); }
TEST("catches version 3") { catches<Ranges<3>>("one addition that meets several ranges"); }
TEST("catches version 4") { catches<Ranges<4>>("count after an overlap"); }
TEST("catches version 5") { catches<Ranges<5>>("where first_missing starts from"); }
TEST("catches version 6") { catches<Ranges<6>>("how many ranges a set can hold"); }
TEST("catches version 7") { catches<Ranges<7>>("which side the new range touches"); }
TEST("catches version 8") { catches<Ranges<8>>("how large a sequence number can be"); }
TEST("catches version 9") { catches<Ranges<9>>("asking the same question before and after an addition"); }
