## Task

Take apart the outermost layer of a packet.

```cpp
struct EthernetFrame {
    std::array<std::uint8_t, 6> destination{};
    std::array<std::uint8_t, 6> source{};
    std::optional<std::uint16_t> vlan;   // the VLAN id, if the frame is tagged
    std::uint16_t type = 0;              // 0x0800 for IPv4
    std::span<const std::byte> payload;
};

std::optional<EthernetFrame> parse_ethernet(std::span<const std::byte> frame);
```

An untagged frame has 14 bytes of header:

| Offset | Size | Field |
|---|---|---|
| 0 | 6 | Destination address |
| 6 | 6 | Source address |
| 12 | 2 | Type |

If the field at offset 12 is `0x8100`, the frame has a VLAN tag. The next 2 bytes hold 3 bits of priority, 1 flag bit, then a 12-bit VLAN id. The real type follows at offset 16, and the payload starts at 18.

## Requirements

- All fields are big-endian.
- Return `nullopt` if the frame is too short to hold its header, including the tag if there is one. An empty payload is fine.
- Handle one tag. If the type after the tag is another tag type, just return that value as `type`.
- `payload` points into `frame`. The frame check sequence has already been removed, as it normally is before software sees a frame.

## Example

```
01 00 5e 01 02 03  00 1b 21 aa bb cc  81 00  a0 64  08 00  45 ...
```

This gives VLAN 100, type `0x0800`, and a payload starting with `45`.
