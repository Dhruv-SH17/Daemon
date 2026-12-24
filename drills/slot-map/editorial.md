A handle names a slot, and the slot knows where the value is now. That one extra step lets the values move, so they can always be packed.

Erasing has four steps: move the last value into the hole, tell that value's slot about its new position, shorten the arrays, and raise the generation. Forgetting the second step is the classic bug. It only shows when you look up the value that moved.

The generation is the same idea as the version tag in a [lock-free stack](/problems/lock-free-stack): a reused index alone can't tell you that the thing behind it changed.

Scanning `values()` is as fast as scanning a vector, because it is one. A lookup costs one more memory access than a raw pointer. In return, a stale handle gives you `nullptr` instead of someone else's object.

**Say it aloud:** "I use a slot map when I mostly iterate, but others need to hold on to individual items."
