The CRC treats the input as one long binary number and keeps the remainder of a division, one bit at a time. You don't need to derive it in an interview, but you should recognise it. The usual speed-up is a 256-entry table that handles a byte per step, and there are hardware instructions for some CRCs too.

The rest is exact formatting. One extra separator or one level too many gives a completely different number, and the exchange won't tell you which. So test against a published example first, then against your own book.

A CRC catches accidents, not attacks: anyone can make data with a chosen CRC.

**Say it aloud:** "A checksum tells me that my book is wrong, not why. The answer is always the same: throw it away and recover from a snapshot."
