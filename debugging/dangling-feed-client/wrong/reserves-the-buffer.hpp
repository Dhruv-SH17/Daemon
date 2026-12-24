// Reads a text feed of quotes and trades, and passes them to whoever has subscribed.
// Everything here runs on one thread.
//
//   D|7|MSFT|100            instrument 7 is MSFT, and trades in lots of 100
//   Q|7|41000|300|41010|500 bid price and quantity, then ask price and quantity
//   T|7|41010|200           a trade
//   X|7                     instrument 7 has gone
#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

struct Quote {
    std::string_view name;  // only valid during the call: copy it to keep it
    int instrument = 0;
    std::int64_t bid = 0;
    std::int64_t bid_qty = 0;
    std::int64_t ask = 0;
    std::int64_t ask_qty = 0;
};

struct Trade {
    std::string_view name;  // only valid during the call: copy it to keep it
    int instrument = 0;
    std::int64_t price = 0;
    std::int64_t qty = 0;
};

// ---------- Subscriptions ----------

class Cancellable {
public:
    virtual void cancel(std::uint64_t id) = 0;

protected:
    ~Cancellable() = default;
};

// Keeps a handler subscribed for as long as it lives. It mustn't outlive the hub that it came from.
class Subscription {
public:
    Subscription() = default;
    Subscription(Cancellable& hub, std::uint64_t id) : hub_(&hub), id_(id) {}
    Subscription(const Subscription&) = delete;
    Subscription& operator=(const Subscription&) = delete;
    Subscription(Subscription&& other) noexcept : hub_(std::exchange(other.hub_, nullptr)), id_(other.id_) {}
    Subscription& operator=(Subscription&& other) noexcept {
        if (this != &other) {
            cancel();
            hub_ = std::exchange(other.hub_, nullptr);
            id_ = other.id_;
        }
        return *this;
    }
    ~Subscription() { cancel(); }

    // Stops the calls. Does nothing if it was already cancelled.
    void cancel() {
        if (!hub_) return;
        hub_->cancel(id_);
        hub_ = nullptr;
    }

    bool active() const { return hub_ != nullptr; }

private:
    Cancellable* hub_ = nullptr;
    std::uint64_t id_ = 0;
};

// Passes each event to its handlers, in the order that they subscribed. Handlers mustn't throw.
template <class Event>
class Hub final : public Cancellable {
public:
    using Handler = std::function<void(const Event&)>;

    Hub() = default;
    Hub(const Hub&) = delete;
    Hub& operator=(const Hub&) = delete;

    // The handler is called until the subscription is cancelled or destroyed.
    [[nodiscard]] Subscription subscribe(Handler handler) {
        const std::uint64_t id = ++last_id_;
        // While handlers are running, a new entry could move them, so it waits until they've finished.
        (publishing_ ? added_ : entries_).push_back({id, std::move(handler)});
        return Subscription(*this, id);
    }

    void publish(const Event& event) {
        publishing_ = true;
        for (const Entry& entry : entries_) {
            if (!entry.cancelled) entry.handler(event);
        }
        publishing_ = false;
        std::erase_if(entries_, [](const Entry& entry) { return entry.cancelled; });
        std::move(added_.begin(), added_.end(), std::back_inserter(entries_));
        added_.clear();
    }

    void cancel(std::uint64_t id) override {
        const auto same = [id](const Entry& entry) { return entry.id == id; };
        std::erase_if(added_, same);
        if (!publishing_) {
            std::erase_if(entries_, same);
            return;
        }
        // The handler may be the one that's running, so only mark it. publish() removes it.
        const auto it = std::find_if(entries_.begin(), entries_.end(), same);
        if (it != entries_.end()) it->cancelled = true;
    }

    std::size_t size() const {
        const auto live = std::count_if(entries_.begin(), entries_.end(), [](const Entry& entry) { return !entry.cancelled; });
        return static_cast<std::size_t>(live) + added_.size();
    }

private:
    struct Entry {
        std::uint64_t id;
        Handler handler;
        bool cancelled = false;
    };

    std::vector<Entry> entries_;
    std::vector<Entry> added_;  // subscribed while publishing_
    bool publishing_ = false;
    std::uint64_t last_id_ = 0;
};

// ---------- Instruments ----------

struct Instrument {
    int id = 0;
    std::string_view name;
    std::int64_t lot = 1;
};

// Finds instruments by number or by name.
class Directory {
public:
    // Adds an instrument, or changes the one with the same id. Returns false if another one has the name.
    bool define(int id, std::string_view name, std::int64_t lot) {
        if (const auto taken = by_name_.find(name); taken != by_name_.end() && taken->second != id) return false;
        remove(id);
        // Nodes of an unordered_map don't move, so by_name_ can use the instrument's own copy of the name.
        const auto it = by_id_.emplace(id, Instrument{id, name, lot}).first;
        by_name_.emplace(it->second.name, id);
        return true;
    }

    bool remove(int id) {
        const auto it = by_id_.find(id);
        if (it == by_id_.end()) return false;
        by_name_.erase(it->second.name);
        by_id_.erase(it);
        return true;
    }

    // The pointer is good until the instrument is changed or removed.
    const Instrument* find(int id) const {
        const auto it = by_id_.find(id);
        return it == by_id_.end() ? nullptr : &it->second;
    }

    const Instrument* find(std::string_view name) const {
        const auto it = by_name_.find(name);
        return it == by_name_.end() ? nullptr : find(it->second);
    }

    std::size_t size() const { return by_id_.size(); }

private:
    std::unordered_map<int, Instrument> by_id_;
    std::unordered_map<std::string_view, int> by_name_;
};

// ---------- Feed ----------

struct FeedStats {
    std::uint64_t messages = 0;  // lines that were understood
    std::uint64_t malformed = 0;
    std::uint64_t unknown = 0;  // for an instrument that hasn't been defined

    bool operator==(const FeedStats&) const = default;
};

class FeedClient {
public:
    // Names point into the buffer, so it must never move.
    FeedClient() { buffer_.reserve(1 << 20); }

    Hub<Quote>& quotes() { return quotes_; }
    Hub<Trade>& trades() { return trades_; }
    const Directory& directory() const { return directory_; }
    const FeedStats& stats() const { return stats_; }

    // Takes whatever the socket returned, which can end in the middle of a line.
    // The rest of that line is kept until more arrives. Handlers mustn't call this.
    void on_bytes(std::string_view bytes) {
        buffer_.append(bytes);
        const std::string_view all = buffer_;
        std::size_t start = 0;
        for (std::size_t end; (end = all.find('\n', start)) != std::string_view::npos; start = end + 1) {
            on_line(all.substr(start, end - start));
        }
        buffer_.erase(0, start);
    }

    // Bytes that are waiting for the end of their line.
    std::size_t pending() const { return buffer_.size(); }

private:
    static constexpr std::size_t kMaxFields = 6;

    struct Fields {
        std::array<std::string_view, kMaxFields> at;
        std::size_t count = 0;  // kMaxFields + 1 if there were too many
    };

    static Fields split(std::string_view line) {
        Fields f;
        while (true) {
            const std::size_t bar = line.find('|');
            if (f.count == kMaxFields) {
                ++f.count;
                return f;
            }
            f.at[f.count++] = line.substr(0, bar);
            if (bar == std::string_view::npos) return f;
            line.remove_prefix(bar + 1);
        }
    }

    template <class Int>
    static bool parse(std::string_view text, Int& out) {
        const char* const last = text.data() + text.size();
        const auto [end, error] = std::from_chars(text.data(), last, out);
        return error == std::errc{} && end == last;
    }

    void on_line(std::string_view line) {
        const Fields f = split(line);
        const std::string_view type = f.at[0];
        int id = 0;
        if (f.count < 2 || !parse(f.at[1], id)) {
            ++stats_.malformed;
            return;
        }
        bool ok = false;
        if (type == "D" && f.count == 4) ok = on_define(id, f);
        if (type == "Q" && f.count == 6) ok = on_quote(id, f);
        if (type == "T" && f.count == 4) ok = on_trade(id, f);
        if (type == "X" && f.count == 2) ok = on_remove(id);
        ++(ok ? stats_.messages : stats_.malformed);
    }

    bool on_define(int id, const Fields& f) {
        std::int64_t lot = 0;
        if (f.at[2].empty() || !parse(f.at[3], lot) || lot <= 0) return false;
        return directory_.define(id, f.at[2], lot);
    }

    bool on_quote(int id, const Fields& f) {
        Quote q;
        q.instrument = id;
        if (!parse(f.at[2], q.bid) || !parse(f.at[3], q.bid_qty) || !parse(f.at[4], q.ask) || !parse(f.at[5], q.ask_qty)) return false;
        if (const Instrument* i = known(id)) {
            q.name = i->name;
            quotes_.publish(q);
        }
        return true;
    }

    bool on_trade(int id, const Fields& f) {
        Trade t;
        t.instrument = id;
        if (!parse(f.at[2], t.price) || !parse(f.at[3], t.qty)) return false;
        if (const Instrument* i = known(id)) {
            t.name = i->name;
            trades_.publish(t);
        }
        return true;
    }

    bool on_remove(int id) {
        if (known(id)) directory_.remove(id);
        return true;
    }

    const Instrument* known(int id) {
        const Instrument* i = directory_.find(id);
        if (!i) ++stats_.unknown;
        return i;
    }

    std::string buffer_;
    Directory directory_;
    Hub<Quote> quotes_;
    Hub<Trade> trades_;
    FeedStats stats_;
};

// ---------- Users of the feed ----------

// Tells its owner once, the first time that an instrument's spread is at least `width`.
// The callback mustn't destroy the alert.
class SpreadAlert {
public:
    using Callback = std::function<void(const Quote&)>;

    SpreadAlert(FeedClient& feed, std::string name, std::int64_t width, Callback callback)
        : name_(std::move(name)),
          width_(width),
          callback_(std::move(callback)),
          subscription_(feed.quotes().subscribe([this](const Quote& q) { on_quote(q); })) {}

    // The subscription holds the address of this object, so it can't move.
    SpreadAlert(const SpreadAlert&) = delete;
    SpreadAlert& operator=(const SpreadAlert&) = delete;

    bool done() const { return !subscription_.active(); }

private:
    void on_quote(const Quote& q) {
        if (q.name != name_ || q.ask - q.bid < width_) return;
        subscription_.cancel();  // one alert is enough
        callback_(q);
    }

    std::string name_;
    std::int64_t width_;
    Callback callback_;
    Subscription subscription_;
};

// Adds up what has traded, by name, for the whole session.
class VolumeCounter {
public:
    explicit VolumeCounter(FeedClient& feed)
        : subscription_(feed.trades().subscribe([this](const Trade& t) { volumes_[std::string(t.name)] += t.qty; })) {}
    VolumeCounter(const VolumeCounter&) = delete;
    VolumeCounter& operator=(const VolumeCounter&) = delete;

    std::int64_t volume(const std::string& name) const {
        const auto it = volumes_.find(name);
        return it == volumes_.end() ? 0 : it->second;
    }

private:
    std::unordered_map<std::string, std::int64_t> volumes_;
    Subscription subscription_;
};
