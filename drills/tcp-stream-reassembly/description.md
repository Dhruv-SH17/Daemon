## Task

A packet capture shows one direction of a TCP connection as a list of segments. Rebuild the bytes the application saw.

```cpp
class StreamReassembler {
public:
    explicit StreamReassembler(std::uint32_t first_seq);

    std::string on_segment(std::uint32_t seq, std::string_view data);

    std::uint32_t next_seq() const;
    std::size_t buffered() const;
};
```

`first_seq` is the sequence number of the first byte of the stream. `data` holds the bytes numbered `seq`, `seq + 1` and so on.

## Requirements

- `on_segment` returns the bytes that have now become available in order. That's an empty string if the next byte is still missing, or if nothing is new.
- Every byte is returned exactly once, in order.
- Segments can arrive in any order, more than once, and overlap in any way. A retransmission may cover several earlier segments, or only part of one. Where they overlap, the bytes are the same.
- Sequence numbers wrap from `0xffffffff` to 0. Every byte of a segment is less than 2^30 away from `next_seq()`, in either direction.
- `next_seq()` is the number of the next byte to return. `buffered()` is how many different bytes are held because something before them is missing.

## Example

```cpp
StreamReassembler r(1000);
r.on_segment(1000, "BUY ");      // "BUY "
r.on_segment(1007, " AAPL");     // "", buffered() == 5
r.on_segment(1002, "Y 100 AA");  // "100 AAPL", next_seq() == 1012
```
