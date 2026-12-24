#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

class RxRing {
public:
    static constexpr std::size_t buffer_size = 2048;

    RxRing(std::size_t size, std::size_t refill_batch)
        : descriptors_(size), buffers_(size * buffer_size), batch_(refill_batch), tail_(size) {}

    bool card_receive(std::span<const std::byte> frame) {
        if (head_ == tail_ || frame.size() > buffer_size) {
            ++dropped_;
            return false;
        }
        std::ranges::copy(frame, buffer(head_));
        Descriptor& d = descriptor(head_);
        d.length = frame.size();
        d.done = true;  // written last: on real hardware, this is what the driver polls
        ++head_;
        return true;
    }

    template <class Handler>
    std::size_t poll(std::size_t budget, Handler&& handler) {
        std::size_t handled = 0;
        while (handled < budget && descriptor(next_).done) {
            Descriptor& d = descriptor(next_);
            handler(std::span<const std::byte>(buffer(next_), d.length));
            d.done = false;
            ++next_;
            ++handled;
        }
        const std::uint64_t new_tail = next_ + descriptors_.size();
        if (new_tail - tail_ >= batch_) {
            tail_ = new_tail;
            ++doorbells_;
        }
        return handled;
    }

    std::uint64_t dropped() const { return dropped_; }
    std::uint64_t doorbells() const { return doorbells_; }

private:
    struct Descriptor {
        std::size_t length = 0;
        bool done = false;
    };
    std::size_t index(std::uint64_t position) const { return position & (descriptors_.size() - 1); }
    Descriptor& descriptor(std::uint64_t position) { return descriptors_[index(position)]; }
    std::byte* buffer(std::uint64_t position) { return buffers_.data() + index(position) * buffer_size; }

    std::vector<Descriptor> descriptors_;
    std::vector<std::byte> buffers_;
    std::size_t batch_;
    // Positions only go up. The index in the ring is the position modulo its size.
    std::uint64_t head_ = 0;  // the card writes here next
    std::uint64_t next_ = 0;  // the driver reads here next
    std::uint64_t tail_;      // the card may use positions before this one
    std::uint64_t dropped_ = 0, doorbells_ = 0;
};
