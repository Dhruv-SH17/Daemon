On x86-64 Linux with 4-level paging, user-space addresses fit in the low 47 bits, so the top 16 are free. The version goes there, and one ordinary 64-bit CAS covers both parts.

`pop` shows why it matters. It reads `top->next`, then swings the head to it. Between those two steps, others may pop `top`, pop its successor, and push `top` back. The pointer matches again, but `next` is stale, and it points at a node that somebody else now owns. The version has moved on, so the CAS fails.

`next` is atomic because a slow `pop` can read it while another thread, which now owns the node, writes it in `push`. The value is thrown away when the CAS fails, but with a plain pointer the read would still be a data race.

What to say about its limits:

- 16 bits wrap after 65,536 changes. A thread that sleeps through **exactly** a multiple of that many can still be fooled. Indices into a pool leave room for a 32-bit version, and a 128-bit CAS (`cmpxchg16b`) allows 64 bits.
- A version doesn't make it safe to **free** nodes. `top->next` must still be readable memory.
- Linux gives a process addresses above 47 bits only if it asks for them, on CPUs with 5-level paging.

**Say it aloud:** "The version turns 'same pointer' into 'nothing has happened', which is what the algorithm needed in the first place."
