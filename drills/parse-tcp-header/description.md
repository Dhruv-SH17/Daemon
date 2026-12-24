## Task

Decode the start of a TCP segment, as a capture tool does.

```cpp
struct TcpSegment {
    std::uint16_t source_port = 0, destination_port = 0;
    std::uint32_t seq = 0, ack = 0;
    bool fin = false, syn = false, rst = false, psh = false, has_ack = false;
    std::uint16_t window = 0;                 // as sent, not scaled
    std::optional<std::uint16_t> mss;         // option kind 2, length 4
    std::optional<std::uint8_t> window_scale; // option kind 3, length 3
    std::span<const std::byte> payload;
};

std::optional<TcpSegment> parse_tcp(std::span<const std::byte> segment);
```

| Offset | Size | Field |
|---|---|---|
| 0, 2 | 2 each | Source port, destination port |
| 4, 8 | 4 each | Sequence number, acknowledgement number |
| 12 | 1 | High 4 bits: header length in 4-byte words |
| 13 | 1 | Flags, from the lowest bit: FIN, SYN, RST, PSH, ACK, URG, ECE, CWR |
| 14 | 2 | Window |
| 16, 18 | 2 each | Checksum, urgent pointer |
| 20 | | Options, up to the header length |

## Requirements

- All fields are big-endian. The payload is everything after the header.
- Return `nullopt` if the segment is shorter than 20 bytes, or if the header length is below 20 bytes or beyond the end of the segment.
- **Options.** Kind 0 ends the list. Kind 1 is one byte of padding. Any other kind is followed by a length byte that counts the kind, the length and the data.
- Return `nullopt` if an option's length is missing, below 2, or runs past the header, or if the length of kind 2 or 3 is wrong. Skip the kinds you don't know.
- If an option appears twice, the last one counts. Don't check the checksum.

## Example

The options `02 04 05 b4 01 03 03 07` mean an MSS of 1460, one byte of padding, and a window scale of 7.
