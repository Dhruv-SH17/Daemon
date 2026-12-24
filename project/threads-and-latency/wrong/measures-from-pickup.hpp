// Wrong: starts the clock when the packet is picked up, which hides the time in the queue.
#pragma once
#include "types.hpp"
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstring>
#include <span>
#include <thread>
#include <vector>

inline std::uint64_t now_ns() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// Each power of two is split into 16 buckets, so a result is at most 1/16 too high.
class LatencyHistogram {
public:
    void record(std::uint64_t ns) {
        ++buckets_[bucket(ns)];
        ++count_;
        if (ns > max_) max_ = ns;
    }
    std::uint64_t count() const { return count_; }
    std::uint64_t max() const { return max_; }

    std::uint64_t percentile(double p) const {
        if (count_ == 0) return 0;
        auto rank = static_cast<std::uint64_t>(std::ceil(p / 100 * static_cast<double>(count_)));
        rank = rank < 1 ? 1 : rank > count_ ? count_ : rank;
        std::uint64_t seen = 0;
        for (std::size_t i = 0; i < buckets_.size(); ++i)
            if ((seen += buckets_[i]) >= rank) return highest(i) < max_ ? highest(i) : max_;
        return max_;
    }

private:
    static constexpr int kBits = 4;

    static std::size_t bucket(std::uint64_t v) {
        if (v < (1u << kBits)) return static_cast<std::size_t>(v);
        const int shift = std::bit_width(v) - 1 - kBits;  // keeps the top bit and the 4 below it
        return static_cast<std::size_t>(((shift + 1) << kBits) + static_cast<int>((v >> shift) & ((1u << kBits) - 1)));
    }
    static std::uint64_t highest(std::size_t i) {
        if (i < (1u << kBits)) return i;
        const int shift = static_cast<int>(i >> kBits) - 1;
        const std::uint64_t top = (1u << kBits) | (i & ((1u << kBits) - 1));
        return (top << shift) + ((std::uint64_t{1} << shift) - 1);
    }

    std::array<std::uint64_t, (64 - kBits + 1) << kBits> buckets_{};
    std::uint64_t count_ = 0, max_ = 0;
};

// One thread calls publish. The pipeline's own thread passes each packet to System::on_packet.
template <class System, std::size_t Capacity = 1024>
class Pipeline {
    static_assert(std::has_single_bit(Capacity));

public:
    explicit Pipeline(System& system) : system_(system), slots_(Capacity) {}
    ~Pipeline() { stop(); }
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    void start() {
        if (thread_.joinable()) return;
        stopping_.store(false, std::memory_order_relaxed);
        thread_ = std::thread([this] { run(); });
    }

    // Handles every packet that was published, then ends the thread.
    void stop() {
        if (!thread_.joinable()) return;
        stopping_.store(true, std::memory_order_release);
        thread_.join();
    }

    bool publish(std::span<const std::byte> packet, std::uint64_t received) {
        if (packet.size() > kMaxPacket) return false;
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail - seen_head_ == Capacity) {
            seen_head_ = head_.load(std::memory_order_acquire);
            if (tail - seen_head_ == Capacity) return false;
        }
        Slot& s = slots_[tail % Capacity];
        if (!packet.empty()) std::memcpy(s.bytes.data(), packet.data(), packet.size());
        s.size = packet.size(), s.received = received;
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    // Read this only after stop.
    const LatencyHistogram& latency() const { return latency_; }

private:
    struct Slot {
        std::uint64_t received;
        std::size_t size;
        std::array<std::byte, kMaxPacket> bytes;
    };

    void run() {
        std::size_t head = head_.load(std::memory_order_relaxed);
        while (true) {
            const bool last = stopping_.load(std::memory_order_acquire);  // read before looking for packets
            const std::size_t tail = tail_.load(std::memory_order_acquire);
            for (; head != tail; ++head) {
                const Slot& s = slots_[head % Capacity];
                const std::uint64_t started = now_ns();
                system_.on_packet(std::span(s.bytes.data(), s.size), started);
                latency_.record(now_ns() - started);
                head_.store(head + 1, std::memory_order_release);
            }
            if (last) return;
            system_.on_timer(now_ns());
        }
    }

    System& system_;
    std::vector<Slot> slots_;
    LatencyHistogram latency_;
    std::thread thread_;
    alignas(64) std::atomic<std::size_t> head_{0};
    alignas(64) std::atomic<std::size_t> tail_{0};
    std::size_t seen_head_ = 0;  // the publisher's last look at head_
    alignas(64) std::atomic<bool> stopping_{false};
};
