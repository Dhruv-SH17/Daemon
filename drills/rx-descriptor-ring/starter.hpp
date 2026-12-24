#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

class RxRing {
public:
    static constexpr std::size_t buffer_size = 2048;

    RxRing(std::size_t size, std::size_t refill_batch) { (void)size, (void)refill_batch; }  // TODO

    bool card_receive(std::span<const std::byte> frame) {
        (void)frame;  // TODO
        return false;
    }

    template <class Handler>
    std::size_t poll(std::size_t budget, Handler&& handler) {
        (void)budget, (void)handler;  // TODO
        return 0;
    }

    std::uint64_t dropped() const { return 0; }    // TODO
    std::uint64_t doorbells() const { return 0; }  // TODO
};
