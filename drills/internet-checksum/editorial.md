Add everything into a wide integer and fold at the end. Folding inside the loop also works, but does more work per word.

The `while` matters. `0x1ffff` folds to `0x10000`, which still has a carry. After the second fold no more are possible for a 32-bit sum, but a loop is easier to defend than a count.

To verify, there's no need to blank the checksum field and compare. The field holds the complement of the rest, so an intact block always sums to `0xffff`.

The sum is weak: it can't notice two 16-bit words being swapped. That's one reason Ethernet frames also carry a CRC, and why some exchange protocols add checks of their own. In production the network card normally computes both.

UDP and TCP add a **pseudo-header** to the sum: source and destination IP, protocol and length. That catches packets delivered to the wrong address.

**Say it aloud:** "It's a ones' complement sum of 16-bit words, so carries wrap round to the bottom, and a valid block sums to all ones."
