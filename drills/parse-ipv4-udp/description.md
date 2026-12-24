## Task

Given the payload of an Ethernet frame, find the UDP datagram inside it.

```cpp
struct Datagram {
    std::uint32_t source_ip = 0, destination_ip = 0;
    std::uint16_t source_port = 0, destination_port = 0;
    std::span<const std::byte> payload;
};

std::optional<Datagram> parse_ipv4_udp(std::span<const std::byte> packet);
```

The parts of the IPv4 header you need:

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | Version (high 4 bits), header length in 4-byte words (low 4 bits) |
| 2 | 2 | Total length: IP header plus everything after it |
| 6 | 2 | 1 reserved bit, "don't fragment", "more fragments", then a 13-bit fragment offset |
| 9 | 1 | Protocol: 17 for UDP |
| 12 | 4 | Source address |
| 16 | 4 | Destination address |

The UDP header follows: source port, destination port, length (header plus payload) and checksum, 2 bytes each.

## Requirements

Everything is big-endian. `10.0.0.1` becomes `0x0a000001`. Return `nullopt` if any of these is true:

- the version isn't 4, or the header length is below 20 bytes
- the total length is below the header length, or more than `packet.size()`
- the packet is a fragment: "more fragments" is set, or the fragment offset isn't zero
- the protocol isn't UDP
- the UDP length is below 8, or more than the space left inside the IP total length

Bytes after the total length are padding and must be ignored. `payload` has exactly the UDP length minus 8 bytes. Don't check checksums.

## Example

A 60-byte buffer holds an IP packet with total length 30. The UDP length is 10, so the payload is the 2 bytes at offsets 28 and 29. The other 30 bytes are padding.
