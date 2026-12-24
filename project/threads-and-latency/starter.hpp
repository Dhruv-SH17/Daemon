#pragma once
#include "types.hpp"
#include <atomic>
#include <chrono>
#include <span>
#include <thread>
#include <vector>

inline std::uint64_t now_ns() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// Counts values in buckets, so its size doesn't depend on how many there are.
class LatencyHistogram {
public:
    void record(std::uint64_t ns) {
        // TODO
        (void)ns;
    }
    std::uint64_t count() const { return 0; }  // TODO
    std::uint64_t max() const { return 0; }    // TODO

    std::uint64_t percentile(double p) const {
        // TODO
        (void)p;
        return 0;
    }
};

// One thread calls publish. The pipeline's own thread passes each packet to System::on_packet.
template <class System, std::size_t Capacity = 1024>
class Pipeline {
    static_assert(Capacity >= 1 && (Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
    explicit Pipeline(System& system) : system_(system) {}
    ~Pipeline() { stop(); }
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    void start() {
        // TODO
    }

    // Handles every packet that was published, then ends the thread.
    void stop() {
        // TODO
    }

    // Returns false if the queue is full or the packet is too large.
    bool publish(std::span<const std::byte> packet, std::uint64_t received) {
        // TODO
        (void)packet, (void)received;
        return false;
    }

    // Read this only while stopped.
    const LatencyHistogram& latency() const { return latency_; }

private:
    System& system_;
    LatencyHistogram latency_;
    // TODO: the queue, the thread, and how to tell it to stop
};
