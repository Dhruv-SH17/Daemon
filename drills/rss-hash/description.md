## Task

With receive side scaling (RSS), a network card has several receive queues, each served by its own core. It hashes the addresses and ports of each packet, so that one connection always goes to the same queue. The usual hash is called Toeplitz. Write it.

```cpp
std::uint32_t rss_hash(std::span<const std::uint8_t, 40> key,
                       std::uint32_t source_ip, std::uint32_t destination_ip,
                       std::uint16_t source_port, std::uint16_t destination_port);

std::uint16_t rss_queue(std::uint32_t hash, std::span<const std::uint16_t> table);
```

## Requirements

**`rss_hash`**

- The input is 12 bytes: source IP, destination IP, source port, destination port, each in big-endian order.
- Number the bits of the input and of the key from 0, starting with the highest bit of the first byte.
- Start with 0. For every input bit `i` that is 1, XOR the result with the 32 bits of the key that start at bit `i`. Key bit `i` is the highest of those 32.

**`rss_queue`** looks up the queue in the card's indirection table. The table's size is a power of 2, and the index is the low bits of the hash.

## Example

With the widely used default key (it's in the tests), a packet from 66.9.149.187 port 2794 to 161.142.100.80 port 1766 hashes to `0x51ccc178`.

With a key of 40 zero bytes, every hash is 0, so every packet goes to the first entry of the table.
