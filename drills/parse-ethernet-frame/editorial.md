Check the length, read the fixed part, and check again only if a tag makes the header longer. Every parser in this track has that shape: **check, read, then check what the last read told you about**.

Build 16-bit values from bytes rather than casting the pointer. The IP header after a 14-byte Ethernet header is often misaligned, and a cast would be undefined behaviour.

VLANs split one physical network into several logical ones. A capture from a switch port often contains tags even when the application never sees them, so parsers that assume a 14-byte header fail on real captures.
