#include "solution.hpp"
#include "harness.hpp"
#include <functional>
#include <map>
#include <random>

namespace {

struct Crash {};

// Two files on a disk. It can stop the program at any call, and lose or damage bytes that weren't synced.
struct FakeDisk {
    std::string log, snapshot;
    std::size_t synced = 0;    // this much of the log survives a crash
    int appends = 0, syncs = 0, writes = 0;
    int fail_at = -1;          // the write call, counted from 0, that throws
    bool before = false;       // whether that call throws before or after having its effect
    bool dead = false;

    template <class F>
    void write(F&& effect) {
        if (dead) return;
        const bool fails = writes++ == fail_at;
        if (!(fails && before)) effect();
        if (fails) {
            dead = true;
            throw Crash{};
        }
    }

    std::string read_log() { return log; }
    std::string read_snapshot() { return snapshot; }
    void append_log(std::string_view bytes) {
        write([&] { ++appends; log += bytes; });
    }
    void sync_log() {
        write([&] { ++syncs; synced = log.size(); });
    }
    void truncate_log(std::size_t size) {
        write([&] {
            CHECK_MSG(size <= log.size(), "truncate_log can only make the log shorter");
            log.resize(size);
            synced = size;
        });
    }
    void replace_snapshot(std::string_view bytes) {
        write([&] { snapshot = bytes; });
    }

    // What the next process finds, when `kept` of the unsynced bytes survived.
    FakeDisk reboot(std::size_t kept) const {
        FakeDisk d;
        d.snapshot = snapshot;
        d.log = log.substr(0, synced + std::min(kept, log.size() - synced));
        d.synced = d.log.size();
        return d;
    }
    std::size_t unsynced() const { return log.size() - synced; }
};

using Store = KvStore<FakeDisk>;
using Model = std::map<std::string, std::string>;

// Every key that any test uses, so that a store can be compared with a model through its interface.
const std::vector<std::string> kKeys{"", "a", "b", "c", "d", std::string("\0\n", 2)};

std::string text(const Model& m) {
    std::string s;
    for (const auto& k : kKeys) if (auto it = m.find(k); it != m.end()) s += "[" + k + "=" + it->second + "]";
    return s + " " + std::to_string(m.size()) + " keys";
}
std::string text(const Store& store) {
    std::string s;
    for (const auto& k : kKeys) if (const auto v = store.get(k)) s += "[" + k + "=" + *v + "]";
    return s + " " + std::to_string(store.size()) + " keys";
}
std::string recovered(FakeDisk d) {
    Store s(d);
    return text(s);
}

// A fixed list of steps, each of which changes a store and the model in the same way.
struct Step { std::function<void(Store&)> run; std::function<void(Model&)> apply; };

Step put(std::string k, std::string v) {
    return {[=](Store& s) { s.put(k, v); }, [=](Model& m) { m[k] = v; }};
}
Step erase(std::string k) {
    return {[=](Store& s) { s.erase(k); }, [=](Model& m) { m.erase(k); }};
}
Step batch(std::vector<std::pair<std::string, std::optional<std::string>>> ops) {
    return {[=](Store& s) {
                WriteBatch b;
                for (const auto& [k, v] : ops) v ? b.put(k, *v) : b.erase(k);
                s.commit(b);
            },
            [=](Model& m) {
                for (const auto& [k, v] : ops) {
                    if (v) m[k] = *v;
                    else m.erase(k);
                }
            }};
}
Step checkpoint() {
    return {[](Store& s) { s.checkpoint(); }, [](Model&) {}};
}

const std::vector<Step>& script() {
    static const std::vector<Step> s{
        put("a", "1"), batch({{"b", "2"}, {"c", "3"}, {"a", std::nullopt}}), put("", "empty key"), checkpoint(),
        put("a", "4"), batch({{"b", std::nullopt}, {"d", ""}, {"d", "5"}, {"c", "6"}}), erase("c"), checkpoint(), erase(""), put("b", "7")};
    return s;
}

}  // namespace

SAMPLE("data survives a restart") {
    FakeDisk disk;
    {
        Store store(disk);
        store.put("a", "100");
        WriteBatch b;
        b.put("b", "50");
        b.erase("a");
        store.commit(b);
        CHECK_EQ(text(store), std::string("[b=50] 1 keys"));
    }
    CHECK_EQ(recovered(disk.reboot(0)), std::string("[b=50] 1 keys"));
}

SAMPLE("a torn write is ignored") {
    FakeDisk disk;
    std::size_t first = 0;
    {
        Store store(disk);
        store.put("a", "1");
        first = disk.log.size();
        store.put("b", "2");
    }
    disk.log.resize(disk.log.size() - 1);
    CHECK_EQ(recovered(disk), std::string("[a=1] 1 keys"));
    disk.log.resize(first);
    CHECK_EQ(recovered(disk), std::string("[a=1] 1 keys"));
}

TEST("an empty disk is an empty store, and opening it writes nothing") {
    FakeDisk disk;
    Store store(disk);
    CHECK_EQ(store.size(), 0u);
    CHECK(!store.get("a").has_value());
    CHECK_EQ(disk.writes, 0);
}

TEST("batches apply in order, and missing keys can be erased") {
    FakeDisk disk;
    Store store(disk);
    batch({{"a", "1"}, {"a", std::nullopt}, {"b", std::nullopt}, {"b", "2"}, {"b", "3"}}).run(store);
    CHECK_EQ(text(store), std::string("[b=3] 1 keys"));
    store.erase("nothing");
    CHECK_EQ(recovered(disk), std::string("[b=3] 1 keys"));
}

TEST("one append and one sync for each commit") {
    FakeDisk disk;
    Store store(disk);
    store.put("a", "1");
    CHECK_EQ(disk.appends, 1);
    CHECK_EQ(disk.syncs, 1);
    WriteBatch b;
    for (int i = 0; i < 100; ++i) b.put("k" + std::to_string(i), "v");
    store.commit(b);
    CHECK_EQ(disk.appends, 2);
    CHECK_EQ(disk.syncs, 2);
    CHECK_EQ(disk.writes, 4);
    store.erase("a");
    CHECK_EQ(disk.syncs, 3);
    CHECK_EQ(store.size(), 100u);
}

TEST("binary and empty keys and values") {
    FakeDisk disk;
    const std::string odd("\0\n", 2), all = [] { std::string s; for (int i = 0; i < 256; ++i) s += static_cast<char>(i); return s; }();
    for (const bool with_checkpoint : {false, true}) {
        Store store(disk);
        store.put(odd, all);
        store.put("", "");
        if (with_checkpoint) store.checkpoint();
        Store again(disk);
        CHECK(again.get(odd) == all);
        CHECK(again.get("") == std::string());
        CHECK_EQ(again.size(), 2u);
    }
}

TEST("a checkpoint empties the log and keeps the data") {
    FakeDisk disk;
    {
        Store store(disk);
        for (int i = 0; i < 500; ++i) store.put("a", std::to_string(i));
        store.put("b", "x");
        store.checkpoint();
        CHECK_EQ(disk.log.size(), 0u);
        CHECK_EQ(text(store), std::string("[a=499][b=x] 2 keys"));
        store.erase("b");
    }
    CHECK_EQ(recovered(disk), std::string("[a=499] 1 keys"));
}

TEST("a store emptied before a checkpoint stays empty") {
    FakeDisk disk;
    {
        Store store(disk);
        store.put("a", "1");
        store.checkpoint();
        store.erase("a");
        store.checkpoint();
    }
    CHECK_EQ(recovered(disk), std::string(" 0 keys"));
}

TEST("writes after a torn record can be recovered") {
    FakeDisk disk;
    {
        Store store(disk);
        store.put("a", "1");
        store.put("b", "2");
    }
    disk.log.resize(disk.log.size() - 3);
    {
        Store store(disk);
        store.put("c", "3");
    }
    CHECK_EQ(recovered(disk), std::string("[a=1][c=3] 2 keys"));
}

TEST("a crash at every step loses nothing that was confirmed") {
    int total = 0;
    {
        FakeDisk disk;
        Store store(disk);
        for (const Step& s : script()) s.run(store);
        total = disk.writes;
    }
    for (int at = 0; at < total; ++at) {
        for (const bool before : {true, false}) {
            FakeDisk disk;
            disk.fail_at = at;
            disk.before = before;
            Model model;      // everything confirmed before the crash
            Model attempted;  // the same, with the step that was interrupted
            try {
                Store store(disk);
                for (const Step& s : script()) {
                    attempted = model;
                    s.apply(attempted);
                    s.run(store);
                    model = attempted;
                }
            } catch (const Crash&) {
            }
            for (std::size_t kept = 0; kept <= disk.unsynced(); ++kept) {
                FakeDisk next = disk.reboot(kept);
                std::string got;
                {
                    Store store(next);
                    got = text(store);
                    CHECK_MSG(got == text(model) || got == text(attempted),
                              "crashed at write " + std::to_string(at) + " with " + std::to_string(kept) + " unsynced bytes kept: expected " +
                                  text(model) + " or " + text(attempted) + ", got " + got);
                    store.put("d", "after");
                }
                Model after = got == text(model) ? model : attempted;
                after["d"] = "after";
                CHECK_EQ(recovered(next.reboot(0)), text(after));
            }
        }
    }
}

TEST("any damaged byte in the log is noticed") {
    FakeDisk disk;
    std::vector<std::size_t> ends;
    std::vector<std::string> states{text(Model{})};
    {
        Store store(disk);
        Model model;
        for (const Step& s : {put("a", "1"), batch({{"b", "2"}, {"c", "3"}}), erase("a"), put("a", "9")}) {
            s.run(store);
            s.apply(model);
            ends.push_back(disk.log.size());
            states.push_back(text(model));
        }
    }
    for (std::size_t at = 0; at < disk.log.size(); ++at) {
        for (const int flip : {0x01, 0x40, 0xFF}) {
            FakeDisk bad = disk;
            bad.log[at] = static_cast<char>(bad.log[at] ^ flip);
            std::size_t intact = 0;
            while (ends[intact] <= at) ++intact;
            CHECK_EQ(recovered(bad), states[intact]);
        }
    }
}

TEST("garbage after the log is ignored") {
    FakeDisk disk;
    { Store store(disk); store.put("a", "1"); }
    std::mt19937 rng(41);
    for (int i = 0; i < 500; ++i) {
        FakeDisk bad = disk;
        for (unsigned n = rng() % 50; n > 0; --n) bad.log += static_cast<char>(i == 0 ? 0 : rng());
        CHECK_EQ(recovered(bad), std::string("[a=1] 1 keys"));
    }
    disk.log += std::string(4096, '\0');
    CHECK_EQ(recovered(disk), std::string("[a=1] 1 keys"));
}

TEST("a damaged snapshot is an error") {
    FakeDisk disk;
    {
        Store store(disk);
        store.put("a", "1");
        store.put("b", "2");
        store.checkpoint();
    }
    for (std::size_t at = 0; at < disk.snapshot.size(); ++at) {
        FakeDisk bad = disk;
        bad.snapshot[at] = static_cast<char>(bad.snapshot[at] ^ 0x10);
        CHECK_THROWS_AS(Store(bad), std::runtime_error);
    }
    FakeDisk cut = disk;
    cut.snapshot.pop_back();
    CHECK_THROWS_AS(Store(cut), std::runtime_error);
}

TEST("a failed write isn't visible, and stops the store") {
    for (const int fail_at : {2, 3}) {  // the append, then the sync, of the second put
        FakeDisk disk;
        disk.fail_at = fail_at;
        disk.before = true;
        Store store(disk);
        store.put("a", "1");
        CHECK_THROWS_AS(store.put("a", "2"), Crash);
        CHECK(store.get("a") == std::string("1"));
        disk.dead = false;  // the disk works again, but the log can't be trusted
        const int writes = disk.writes;
        CHECK_THROWS_AS(store.put("b", "3"), std::runtime_error);
        CHECK_THROWS_AS(store.erase("a"), std::runtime_error);
        CHECK_THROWS_AS(store.checkpoint(), std::runtime_error);
        CHECK_EQ(disk.writes, writes);
        CHECK_EQ(text(store), std::string("[a=1] 1 keys"));
    }
}

TEST("matches a map through random operations and restarts") {
    std::mt19937 rng(43);
    FakeDisk disk;
    Model model;
    for (int life = 0; life < 40; ++life) {
        Store store(disk);
        CHECK_EQ(text(store), text(model));
        for (int i = 0; i < 25; ++i) {
            const std::string k = kKeys[rng() % kKeys.size()];
            const unsigned op = rng() % 10;
            const Step s = op < 5 ? put(k, std::to_string(rng() % 1000)) : op < 7 ? erase(k) : op < 9 ? batch({{k, "x"}, {"a", std::nullopt}, {"b", "y"}}) : checkpoint();
            s.run(store);
            s.apply(model);
            CHECK_EQ(text(store), text(model));
        }
    }
}
