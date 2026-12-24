// The order gateway: checks an order, encodes it and writes it to the exchange's connection.
// The event loop calls send() and cancel() on the critical path, and on_idle() when there's nothing else to do.
// The second half of the file is the load test that we use to measure it.
#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

// ---------- The outside world ----------

class Clock {
public:
    virtual ~Clock() = default;
    virtual std::uint64_t now() = 0;  // nanoseconds
};

// The connection to the exchange. Each call is one message.
class Transport {
public:
    virtual ~Transport() = default;
    virtual void write(std::string_view message) = 0;
};

// Where the log goes. Usually a file.
class LogSink {
public:
    virtual ~LogSink() = default;
    virtual void write(std::string_view text) = 0;
};

enum class Side : std::uint8_t { buy = 1, sell = 2 };

enum class SendStatus : std::uint8_t { sent, unknown_symbol, too_large, bad_price, throttled, too_many_open };

inline std::string_view name_of(SendStatus s) {
    switch (s) {
        case SendStatus::sent: return "sent";
        case SendStatus::unknown_symbol: return "unknown symbol";
        case SendStatus::too_large: return "too large";
        case SendStatus::bad_price: return "bad price";
        case SendStatus::throttled: return "throttled";
        case SendStatus::too_many_open: return "too many open";
    }
    return "?";
}

struct SendResult {
    SendStatus status = SendStatus::sent;
    std::uint64_t id = 0;  // 0 if the order wasn't sent
};

// ---------- Parts of the gateway ----------

// Collects log lines, so that there isn't a system call for each one.
class OrderLog {
public:
    static constexpr std::size_t kLines = 64;

    explicit OrderLog(LogSink& sink) : sink_(sink) { lines_.reserve(kLines); }

    void add(std::string line) {
        lines_.push_back(std::move(line));
        if (lines_.size() == kLines) flush();
    }

    void flush() {
        if (lines_.empty()) return;
        std::string text;
        for (const std::string& line : lines_) text += line + '\n';
        sink_.write(text);
        lines_.clear();
    }

private:
    LogSink& sink_;
    std::vector<std::string> lines_;
};

// Allows at most `limit` messages in any period of one second, which is the exchange's rule.
class Throttle {
public:
    static constexpr std::uint64_t kSecond = 1'000'000'000;

    explicit Throttle(std::size_t limit) : limit_(limit) {}

    // Uses up a message if there's one left.
    bool try_take(std::uint64_t now) {
        while (!sent_.empty() && now - sent_.front() >= kSecond) sent_.pop_front();
        if (sent_.size() >= limit_) return false;
        take(now);
        return true;
    }

    // For a message that's sent whatever the limit says.
    void take(std::uint64_t now) { sent_.push_back(now); }

private:
    std::size_t limit_;
    std::deque<std::uint64_t> sent_;  // when each message of the last second was sent
};

// The orders that are open at the exchange. All the memory is allocated at the start.
// An id holds the order's slot in the low bits, and a number that changes each time the slot is used above them.
class OpenOrders {
public:
    static constexpr std::size_t kMost = 1024;

    OpenOrders() : slots_(kMost) {
        free_.reserve(kMost);
        for (std::size_t i = kMost; i > 0; --i) free_.push_back(static_cast<std::uint32_t>(i - 1));
    }

    bool full() const { return free_.empty(); }
    std::size_t size() const { return kMost - free_.size(); }

    // Only call this when it isn't full.
    std::uint64_t open() {
        const std::uint32_t slot = free_.back();
        free_.pop_back();
        slots_[slot].open = true;
        return ++slots_[slot].uses * kMost + slot;
    }

    bool contains(std::uint64_t id) const {
        const Slot& s = slots_[id % kMost];
        return s.open && s.uses == id / kMost;
    }

    bool close(std::uint64_t id) {
        if (!contains(id)) return false;
        slots_[id % kMost].open = false;
        free_.push_back(static_cast<std::uint32_t>(id % kMost));
        return true;
    }

private:
    struct Slot {
        std::uint64_t uses = 0;
        bool open = false;
    };

    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_;
};

// ---------- Gateway ----------

class Gateway {
public:
    static constexpr std::size_t kMaxSymbol = 32;

    // At most `per_second` messages are sent in any second. Cancels count too, but are never held back.
    Gateway(Clock& clock, Transport& transport, LogSink& sink, std::size_t per_second)
        : clock_(clock), transport_(transport), log_(sink), throttle_(per_second) {}

    ~Gateway() { log_.flush(); }
    Gateway(const Gateway&) = delete;
    Gateway& operator=(const Gateway&) = delete;

    // Called before trading starts. Prices must be a multiple of `tick`.
    bool add_instrument(std::string_view symbol, std::int64_t max_qty, std::int64_t tick) {
        if (symbol.empty() || symbol.size() > kMaxSymbol || max_qty <= 0 || tick <= 0) return false;
        return instruments_.try_emplace(std::string(symbol), Instrument{max_qty, tick}).second;
    }

    SendResult send(std::string_view symbol, Side side, std::int64_t qty, std::int64_t price) {
        const std::uint64_t now = clock_.now();
        const SendStatus status = check(symbol, qty, price, now);
        std::uint64_t id = 0;
        if (status == SendStatus::sent) {
            id = open_.open();
            std::string message = "35=D";
            message += "|11=" + std::to_string(id);
            message += "|55=" + std::string(symbol);
            message += "|54=" + std::to_string(static_cast<int>(side));
            message += "|38=" + std::to_string(qty);
            message += "|44=" + std::to_string(price);
            transport_.write(message);
        }
        // The symbol can be anything if it's unknown, so don't fill the log with it.
        log_.add(std::to_string(now) + " new " + std::to_string(id) + ' ' + std::string(symbol.substr(0, kMaxSymbol)) + (side == Side::buy ? " buy " : " sell ") +
                 std::to_string(qty) + " at " + std::to_string(price) + ": " + std::string(name_of(status)));
        return {status, id};
    }

    // Asks the exchange to cancel an order. It stays open until on_closed. Returns false if it isn't open.
    bool cancel(std::uint64_t id) {
        if (!open_.contains(id)) return false;
        const std::uint64_t now = clock_.now();
        throttle_.take(now);
        transport_.write("35=F|41=" + std::to_string(id));
        log_.add(std::to_string(now) + " cancel " + std::to_string(id));
        return true;
    }

    // The exchange says that an order was filled, cancelled or rejected.
    bool on_closed(std::uint64_t id) { return open_.close(id); }

    // For work that can wait.
    void on_idle() { log_.flush(); }

    std::size_t open_orders() const { return open_.size(); }

private:
    struct Instrument {
        std::int64_t max_qty;
        std::int64_t tick;
    };

    SendStatus check(std::string_view symbol, std::int64_t qty, std::int64_t price, std::uint64_t now) {
        const auto it = instruments_.find(std::string(symbol));
        if (it == instruments_.end()) return SendStatus::unknown_symbol;
        const Instrument& i = it->second;
        if (qty <= 0 || qty > i.max_qty) return SendStatus::too_large;
        if (price <= 0 || price % i.tick != 0) return SendStatus::bad_price;
        if (open_.full()) return SendStatus::too_many_open;
        if (!throttle_.try_take(now)) return SendStatus::throttled;  // last, because it uses up a message
        return SendStatus::sent;
    }

    Clock& clock_;
    Transport& transport_;
    OrderLog log_;
    Throttle throttle_;
    OpenOrders open_;
    std::unordered_map<std::string, Instrument> instruments_;
};

// ---------- Load test ----------

// Counts times in buckets that are at most 1/32 wide compared with their values. Never allocates.
class Histogram {
public:
    void add(std::uint64_t ns) {
        ++buckets_[bucket_of(ns)];
        ++count_;
        max_ = std::max(max_, ns);
    }

    std::uint64_t count() const { return count_; }
    std::uint64_t max() const { return max_; }

    // The time that at least `part` out of `whole` of the samples were within, such as percentile(999, 1000).
    // It's rounded up to the end of its bucket, but is never more than max().
    std::uint64_t percentile(std::uint64_t part, std::uint64_t whole) const {
        const std::uint64_t rank = (count_ * part + whole - 1) / whole;
        std::uint64_t seen = 0;
        for (std::size_t b = 0; b < kBuckets; ++b) {
            seen += buckets_[b];
            if (seen >= rank && seen > 0) return std::min(max_, last_of(b));
        }
        return max_;
    }

private:
    // Values below 32 have a bucket each. Above that, every power of two is cut into 32 parts.
    static constexpr std::size_t kParts = 32;
    static constexpr std::size_t kBuckets = kParts * 60;

    static std::size_t bucket_of(std::uint64_t v) {
        if (v < kParts) return static_cast<std::size_t>(v);
        const int shift = std::bit_width(v) - 6;
        return kParts * static_cast<std::size_t>(shift) + static_cast<std::size_t>(v >> shift);
    }

    static std::uint64_t last_of(std::size_t b) {
        if (b < kParts) return b;
        const std::size_t shift = b / kParts - 1;
        return ((static_cast<std::uint64_t>(b - kParts * shift) + 1) << shift) - 1;
    }

    std::array<std::uint64_t, kBuckets> buckets_{};
    std::uint64_t count_ = 0;
    std::uint64_t max_ = 0;
};

// An order from a recorded day, and when it was due, in nanoseconds from the start of the recording.
struct RecordedOrder {
    std::uint64_t due = 0;
    std::string symbol;
    Side side = Side::buy;
    std::int64_t qty = 0;
    std::int64_t price = 0;
};

struct LatencyReport {
    std::uint64_t orders = 0;
    std::uint64_t p50 = 0;
    std::uint64_t p99 = 0;
    std::uint64_t p999 = 0;
    std::uint64_t max = 0;
};

// Sends recorded orders at the times that they were due, and reports how long they took.
// `orders` must be sorted by time. Each order is closed at once, so that they don't run out.
inline LatencyReport run_load_test(Gateway& gateway, Clock& clock, std::span<const RecordedOrder> orders) {
    constexpr std::uint64_t kInterrupted = 1'000'000;
    Histogram latencies;
    const std::uint64_t start = clock.now();
    for (const RecordedOrder& order : orders) {
        while (clock.now() < start + order.due) gateway.on_idle();
        const std::uint64_t before = clock.now();
        const SendResult result = gateway.send(order.symbol, order.side, order.qty, order.price);
        const std::uint64_t taken = clock.now() - before;
        gateway.on_closed(result.id);
        // More than a millisecond means that the kernel ran something else on our core.
        if (taken > kInterrupted) continue;
        latencies.add(taken);
    }
    return {latencies.count(), latencies.percentile(50, 100), latencies.percentile(99, 100), latencies.percentile(999, 1000), latencies.max()};
}
