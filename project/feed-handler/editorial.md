## Approach

There are three jobs, and it helps to keep them apart: check a packet, decide when to deliver it, and decode it.

**Check everything first.** One pass walks the lengths without calling the handler. After it, decoding needs no checks, and the handler never sees half of a bad packet. Doing both in one pass looks faster, but a packet that turns out to be bad at its fourth message has already changed the book three times, and there's no undo.

**Compare against what's left.** The test is `length > size - at`, not `at + length > size`. Here `at` never passes the end, so the subtraction can't wrap. In formats with 32-bit lengths, the addition can overflow and let a bad length through.

**Hold packets in a ring.** The slot for sequence number `n` is `n % 256`. Only numbers from `next + 1` to `next + 255` are ever held, so two held packets can't want the same slot. A size of 0 marks an empty slot, which works because a well-formed packet has at least 10 bytes.

The bytes have to be copied, because the caller reuses its buffer. Packets that arrive in order are never copied, and they're nearly all of them.

**Read numbers byte by byte.** Shifting bytes together works on any machine and at any alignment. Casting the pointer to `std::uint64_t*` would be undefined behaviour twice over, for alignment and for aliasing. At `-O2`, GCC may turn a fixed-size shift loop into one load and a byte swap. If it doesn't, `std::memcpy` followed by `__builtin_bswap64` does the same job.

## Why on_gap comes before the packet

The messages after a gap may refer to orders you never saw. The books have to know that they can't be trusted before those messages are applied. If `on_gap` came afterwards, a strategy could act on a wrong book in between. It would also throw away a refresh that arrived safely after the gap.

## Complexity

Each packet takes time in proportion to its size. `give_up` looks at up to 255 slots. The window takes about 360 KB, allocated once. Skipping ahead calls `give_up` at most 128 times, because that many runs fit in the window.

## Trade-offs

- **Holding or skipping.** You could apply packet 3 while packet 2 is missing, and mark the book as doubtful. That's faster, and some systems do it, but every later stage has to cope with it.
- **The clock.** `give_up` is called from outside, so this class has no notion of time and its tests are repeatable. Stage 5 supplies the timeout.
- **The window.** A larger one survives longer delays between the lines, but uses more cache.
- **Skipping ahead.** A packet beyond the window means that both lines went quiet for a while, or that you started late. The tempting answer is to drop it, but the next packet is even further ahead. Every packet is then dropped for ever, nothing is held, and nobody ever calls `give_up`. The books look valid and never change, which is the worst way to fail. Skipping has a price too: one packet with a corrupt sequence number makes you skip millions, and then every good packet looks like a duplicate. Real feeds guard against that with checksums, a session id in each packet, and a separate channel of snapshots to check against or start again from.

## Follow-up questions

- **How would you recover a lost packet instead of giving up?** Ask a retransmission server for the missing range, by TCP or by a UDP request, and keep holding later packets. If the range is too large, load a snapshot and apply the packets after it.
- **How do you make use of both lines?** Take whichever copy arrives first. No line is "primary". Count how often each one wins, since a change tells you about the network.
- **How would you make it faster?** Decode in place without copying, skip instruments you don't trade straight after reading the header of each message, and prefetch the order that a message refers to.
- **What if the first packet you see is number 5,000?** You started late. Here you skip to it and report a gap, so each book stays invalid until its next refresh. Most real handlers take a snapshot, then start from the sequence number that the snapshot names.
