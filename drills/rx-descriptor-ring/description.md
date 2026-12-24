## Task

A network card and its driver share a ring of descriptors. Each points to a buffer. The card fills buffers in ring order and marks each descriptor "done". The driver polls for "done", handles the frame, and later gives the descriptor back by writing to a register on the card: the **doorbell**. That write is slow, so drivers give back many at once.

Model both sides in one class. There are no threads.

```cpp
class RxRing {
public:
    static constexpr std::size_t buffer_size = 2048;

    RxRing(std::size_t size, std::size_t refill_batch);

    bool card_receive(std::span<const std::byte> frame);            // the card's side

    template <class Handler>
    std::size_t poll(std::size_t budget, Handler&& handler);        // the driver's side

    std::uint64_t dropped() const;
    std::uint64_t doorbells() const;
};
```

## Requirements

- `size` is a power of 2. `refill_batch` is from 1 to `size`. At the start, the card owns all `size` descriptors.
- **`card_receive`** copies the frame into the next buffer and marks it done. If the card owns no descriptor, or the frame is longer than `buffer_size`, it drops the frame, adds 1 to `dropped()` and returns `false`. It never overwrites a frame that the driver hasn't handled.
- **`poll`** calls `handler(std::span<const std::byte>)` for up to `budget` done frames, oldest first, and returns how many it handled.
- At the end of `poll`, count the descriptors handled but not yet given back, including those from earlier polls. If there are at least `refill_batch`, give them all back with **one** doorbell. Otherwise, keep them.
- Until a descriptor is given back, the card can't use it.
- `doorbells()` counts those writes. Setting up the ring doesn't count.

## Example

```cpp
RxRing ring(4, 2);
// the card receives a, b, c, d: all accepted. Then e: dropped
ring.poll(1, h);   // a. One descriptor held back, no doorbell
// the card receives f: dropped
ring.poll(1, h);   // b. Two held back, so one doorbell
// the card receives g, h: accepted. Then i: dropped
```
