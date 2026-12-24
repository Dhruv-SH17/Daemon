## Task

`10.1.2.0/24` means "every address whose first 24 bits match 10.1.2.0". Parse that notation, and test addresses against it.

```cpp
struct Subnet {
    std::uint32_t network;   // the bits after the prefix are zero
    int prefix;              // 0 to 32
};

std::optional<std::uint32_t> parse_ipv4(std::string_view text);  // "10.1.2.3" gives 0x0a010203
std::optional<Subnet> parse_cidr(std::string_view text);         // "10.1.2.0/24"
bool contains(Subnet subnet, std::uint32_t address);
```

## Requirements

- An address is exactly four decimal numbers from 0 to 255, separated by dots. A prefix is a decimal number from 0 to 32.
- Numbers contain only digits, and have no leading zeros: `0` is valid, `00` and `01` aren't.
- Anything else, including spaces or extra characters, gives `nullopt`.
- `parse_cidr` accepts an address with bits set after the prefix, and clears them. `10.1.2.77/24` gives the network `10.1.2.0`.
- A `/0` subnet contains every address.

## Example

```cpp
auto s = parse_cidr("10.1.2.0/23");
contains(*s, *parse_ipv4("10.1.3.200"));  // true
contains(*s, *parse_ipv4("10.1.4.0"));    // false
```
