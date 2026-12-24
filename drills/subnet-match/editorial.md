Hold an address as one 32-bit number, so a subnet test is an AND and a comparison.

The trap is the mask for `/0`. `~0u << 32` is undefined, and on x86-64 the shift count is taken modulo 32, so it often gives all ones: the default route then matches nothing.

`std::from_chars` doesn't skip spaces, accept a plus sign or need a terminator, which suits strict parsing. It does accept leading zeros. Refuse them, because some old functions such as `inet_aton` read `010` as octal 8.

This drill builds up to longest prefix match, which picks one subnet when several contain the address.
