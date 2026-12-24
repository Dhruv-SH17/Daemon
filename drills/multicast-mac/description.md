## Task

A multicast group is an IPv4 address, but the network card filters on Ethernet addresses. There's a fixed rule for turning one into the other, and it loses information.

```cpp
bool is_multicast(std::uint32_t ip);
std::array<std::uint8_t, 6> multicast_mac(std::uint32_t group);
std::vector<std::uint32_t> groups_with_same_mac(std::uint32_t group);
```

IPv4 multicast addresses are those whose top 4 bits are `1110`: 224.0.0.0 to 239.255.255.255. The Ethernet address is the fixed prefix `01:00:5e`, then a zero bit, then the **low 23 bits** of the group.

## Requirements

- `10.0.0.1` is written as `0x0a000001`.
- `multicast_mac` and `groups_with_same_mac` are only called with multicast addresses.
- `groups_with_same_mac` returns every multicast address that maps to the same Ethernet address, including the one given, in ascending order.

## Example

```cpp
multicast_mac(0xefc00102);   // 239.192.1.2 gives 01:00:5e:40:01:02
multicast_mac(0xe0400102);   // 224.64.1.2 gives the same address
groups_with_same_mac(0xefc00102).size();   // 32
```
