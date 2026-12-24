The first idea is usually a queue: remove old times from the front, then compare the size with the limit. It works, but a call after a quiet period may remove many entries, so the worst case isn't O(1).

You only need to look at one past order: the one sent `max_orders` ago. If it's still in the window, so are all those after it, and the limit is reached. In a ring of that size, it's in the slot that you're about to overwrite.

Counting per fixed window, such as "orders since the start of this second", is a common mistake. It lets through a full quota at the end of one window and another at the start of the next, so twice the limit within an instant.

A **token bucket** is the usual alternative: tokens refill at a steady rate, and each order spends one. It needs only two numbers, but it isn't an exact sliding window.

**Say it aloud:** "I store the last N send times in a ring. If the oldest is still inside the window, I'm at the limit."
