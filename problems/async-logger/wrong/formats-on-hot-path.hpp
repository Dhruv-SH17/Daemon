#pragma once
#include <array>
#include <atomic>
#include <bit>
#include <charconv>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

template <class T>
concept LogArg = std::integral<T> || std::same_as<T, double>;

class AsyncLogger {
    static constexpr std::size_t kMaxArgs = 4;
    static constexpr std::size_t kCacheLine = 64;

    enum class Type : std::uint8_t { None, Signed, Unsigned, Double };
    struct Arg {
        std::uint64_t bits = 0;
        Type type = Type::None;
    };

    // One cache line. seq works as in a bounded MPMC queue: for position p, seq == p means free,
    // seq == p + 1 means published, and seq == p + capacity means free for the next lap.
    struct alignas(kCacheLine) Record {
        std::atomic<std::uint64_t> seq{0};
        std::uint64_t timestamp = 0;
        std::uint32_t format = 0;
        std::array<Type, kMaxArgs> types{};
        std::array<std::uint64_t, kMaxArgs> bits{};
    };

public:
    using Sink = std::function<void(std::string_view line)>;

    AsyncLogger(std::vector<std::string> formats, std::size_t capacity, Sink sink)
        : formats_(std::move(formats)), sink_(std::move(sink)), capacity_(capacity),
          ring_(std::make_unique<Record[]>(capacity)) {
        for (std::size_t i = 0; i < capacity; ++i) ring_[i].seq.store(i, std::memory_order_relaxed);
        thread_ = std::thread([this] { run(); });
    }
    ~AsyncLogger() {
        stop_.store(true, std::memory_order_release);
        thread_.join();
    }
    AsyncLogger(const AsyncLogger&) = delete;
    AsyncLogger& operator=(const AsyncLogger&) = delete;

    template <LogArg... Args>
        requires(sizeof...(Args) <= kMaxArgs)
    bool log(std::uint64_t timestamp, std::uint32_t format, Args... args) noexcept {
        std::uint64_t pos = tail_.load(std::memory_order_relaxed);
        Record* r;
        for (;;) {
            r = &ring_[pos & (capacity_ - 1)];
            const auto diff = static_cast<std::int64_t>(r->seq.load(std::memory_order_acquire) - pos);
            if (diff == 0) {
                if (tail_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) break;
            } else if (diff < 0) {
                dropped_.fetch_add(1, std::memory_order_relaxed);
                return false;
            } else {
                pos = tail_.load(std::memory_order_relaxed);
            }
        }
        const std::array<Arg, kMaxArgs> encoded{encode(args)...};
        char text[128];  // BUG: formats here, on the caller's thread
        std::snprintf(text, sizeof text, "%llu %s %g", static_cast<unsigned long long>(timestamp),
                      formats_[format].c_str(), static_cast<double>(encoded[0].bits));
        r->timestamp = timestamp + (text[0] == '\0');
        r->format = format;
        for (std::size_t i = 0; i < kMaxArgs; ++i) {
            r->types[i] = encoded[i].type;
            r->bits[i] = encoded[i].bits;
        }
        r->seq.store(pos + 1, std::memory_order_release);
        return true;
    }

    void flush() {
        // Every log() that happened before this call claimed a position below target.
        const auto target = tail_.load(std::memory_order_relaxed);
        while (written_.load(std::memory_order_acquire) < target) nap();
    }

    std::uint64_t dropped() const noexcept { return dropped_.load(std::memory_order_relaxed); }

private:
    template <class T>
    static Arg encode(T v) noexcept {
        if constexpr (std::same_as<T, double>) return {std::bit_cast<std::uint64_t>(v), Type::Double};
        else if constexpr (std::signed_integral<T>)
            return {static_cast<std::uint64_t>(static_cast<std::int64_t>(v)), Type::Signed};
        else return {static_cast<std::uint64_t>(v), Type::Unsigned};
    }

    static void nap() { std::this_thread::sleep_for(std::chrono::microseconds(50)); }

    // Background thread only, from here down.
    void run() {
        for (std::uint64_t pos = 0;;) {
            // Read stop_ first: if it was set, everything logged before that is visible to the check below.
            const bool stopping = stop_.load(std::memory_order_acquire);
            Record& r = ring_[pos & (capacity_ - 1)];
            if (r.seq.load(std::memory_order_acquire) != pos + 1) {
                if (stopping) return;
                nap();  // polling keeps log() free of system calls
                continue;
            }
            format(r);
            sink_(line_);
            r.seq.store(pos + capacity_, std::memory_order_release);  // free the slot
            written_.store(++pos, std::memory_order_release);         // let flush() see the sink's work
        }
    }

    template <class T>
    void append(T value) {
        char buf[32];
        const auto result = std::to_chars(buf, buf + sizeof buf, value);
        line_.append(buf, result.ptr);
    }

    void format(const Record& r) {
        line_.clear();  // keeps its memory, so this rarely allocates
        append(r.timestamp);
        line_ += ' ';
        std::string_view f = formats_[r.format];
        for (std::size_t arg = 0;; ++arg) {
            const auto brace = f.find("{}");
            line_ += f.substr(0, brace);
            if (brace == std::string_view::npos) return;
            f.remove_prefix(brace + 2);
            switch (r.types[arg]) {
                case Type::Signed: append(static_cast<std::int64_t>(r.bits[arg])); break;
                case Type::Unsigned: append(r.bits[arg]); break;
                case Type::Double: append(std::bit_cast<double>(r.bits[arg])); break;
                case Type::None: break;
            }
        }
    }

    const std::vector<std::string> formats_;
    const Sink sink_;
    const std::size_t capacity_;
    const std::unique_ptr<Record[]> ring_;
    std::string line_;

    alignas(kCacheLine) std::atomic<std::uint64_t> tail_{0};     // written by logging threads
    alignas(kCacheLine) std::atomic<std::uint64_t> written_{0};  // written by the background thread
    std::atomic<std::uint64_t> dropped_{0};
    std::atomic<bool> stop_{false};
    std::thread thread_;  // last, so everything above exists before it starts
};
