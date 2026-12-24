## Task

This struct holds everything about an instrument. For each market data update, the fast path reads the members marked **hot**. The rest are only used at start-up and in reports.

```cpp
struct Instrument {
    bool halted;               // hot
    double tick_size;          // hot
    char symbol[24];
    std::int64_t bid;          // hot
    std::int32_t bid_qty;      // hot
    char currency[4];
    std::int64_t ask;          // hot
    std::int32_t ask_qty;      // hot
    std::uint64_t prev_volume;
    std::uint64_t last_seq;    // hot
    double limit_up;
    std::uint32_t id;          // hot
    double limit_down;
};
```

It takes 112 bytes, and its hot members are spread over two lines or more. Change it so that the fast path loads one cache line.

## Requirements

- Assume 64-byte lines. All the hot members are on the **first** line of the object, wherever the object is created in the normal way: on the stack, in an array, or with `new`.
- `sizeof(Instrument)` is 128.
- Keep every member, with the same name and type. You may only change their order and the struct's alignment.
- Packing is not allowed.

## Example

After the change, `offsetof(Instrument, last_seq) + 8` is at most 64, and `alignof(Instrument)` is 64.
