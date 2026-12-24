There are three lengths, and each limits the next: the buffer, the IP total length, and the UDP length. Cutting the span down after each check means later code can't stray outside it.

Padding is the detail most people miss. The smallest Ethernet frame is 64 bytes, so a tiny datagram arrives with junk after it. Taking "everything after the headers" as payload works in tests with large messages and fails on heartbeats.

Fragments are refused because only the first one has a UDP header. Market data is sent in packets that fit one frame, so a feed handler treats a fragment as an error.

**Say it aloud:** "I never trust a length field. I check it's at least the minimum and at most what's left, then narrow the span."
