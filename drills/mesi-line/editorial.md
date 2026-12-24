Two ideas keep this short. A write treats all four starting states the same way: remove the other copies, then become `Modified`. If the core was already `Modified` or `Exclusive`, there are no other copies, so the loop finds nothing. And every state change that could lose dirty data goes through one function that counts the write-back.

`Exclusive` is what makes a private variable cheap. The first write after a read needs no message to other cores, because the core knows that nobody else has a copy. Without it, every read-then-write of private data would announce itself to the whole chip.

Real processors use variants. Intel adds a Forward state, and AMD adds Owned, which lets a core share a modified line without writing it back first.

**Say it aloud:** "Many readers or one writer, per line. A write to a shared line has to invalidate every other copy before it can go ahead."
