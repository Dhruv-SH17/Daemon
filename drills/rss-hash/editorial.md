The hash is a sliding window over the key, XORed together at the positions of the 1 bits. It looks odd in software, but it's easy to build in hardware, where all the bits are handled at once.

What it means for a trading system:

- **Order is kept within a connection.** Its packets all go to one queue, and so to one core.
- **Balance isn't guaranteed.** With only a few connections, several can land on one queue. A single busy multicast feed always uses one queue, however many cores you have.
- **The two directions of a connection** normally hash differently. If both must reach one core, use a key that repeats every 16 bits, as in the tests.

When you know exactly which flows matter, don't leave it to a hash. Cards also support explicit rules: "UDP to this group and port goes to queue 5". On Linux, `ethtool -N` sets these on cards that support them.
