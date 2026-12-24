## Task

`tcpdump -w` writes a simple binary format called pcap. Read it from memory.

```cpp
struct Record {
    std::uint64_t time_ns = 0;          // since 1970
    std::uint32_t original_length = 0;  // the size of the packet on the wire
    std::span<const std::byte> data;    // the bytes captured
};

class PcapReader {
public:
    static std::optional<PcapReader> open(std::span<const std::byte> file);
    std::uint32_t link_type() const;    // 1 means Ethernet
    std::optional<Record> next();
    bool truncated() const;
};
```

The file has a 24-byte header, then records.

| File header | Size | | Record header | Size |
|---|---|---|---|---|
| Magic number | 4 | | Seconds | 4 |
| Version | 2 + 2 | | Fraction of a second | 4 |
| Reserved | 8 | | Captured length | 4 |
| Longest capture | 4 | | Original length | 4 |
| Link type | 4 | | then the captured bytes | |

## Requirements

- The magic number is `0xa1b2c3d4` if fractions are in microseconds, or `0xa1b23c4d` if they're in nanoseconds. All fields are in the byte order of the machine that wrote the file, which can be **either order**. The magic number shows which.
- `open` returns `nullopt` if the file is shorter than 24 bytes, or if the magic number is neither of these in either order.
- `next` returns the records in order, then `nullopt`.
- If the file ends part-way through a record, `next` returns `nullopt`, and `truncated()` is `true` from then on. If it ends exactly after a record, `truncated()` stays `false`. It's `false` before the end too.
- The captured length can be smaller than the original, because `tcpdump -s` limits it. The spans point into `file`, which stays alive.
