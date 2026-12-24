The magic number does two jobs. Its byte order gives the file's byte order, and its value gives the time unit. Settle both once in `open`, and `next` has no special cases.

Use the **captured** length to move through the file. The original length is what was on the wire. If you mix them up, the reader works on every file until someone uses `tcpdump -s 96`.

The bounds check is written as `captured > rest_.size() - record_header`. The other way round, `record_header + captured` could wrap where `std::size_t` has 32 bits.

Being able to write this quickly is useful at work too. A small reader plus your own parser lets you replay a day's capture through a feed handler, which is the most realistic test there is.

Newer tools, including Wireshark, save **pcapng** by default. It's a different format made of typed blocks, and starts with `0x0a0d0d0a`. `editcap -F pcap in.pcapng out.pcap` converts it.
