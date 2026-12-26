"Fair" isn't a specification, so the first job is to get one. Here it is: every share goes to someone, and each client is less than one share from their exact part.

**Rounding each client separately** breaks the first half. Three equal clients and 10 shares have 3.33 each, so all three round to 3 and a share goes missing. With 11 shares they all round to 4, and you've given away 12.

**Round down, then hand out what's left.** Rounding down loses less than one share for each client, so fewer are left over than there are clients. One extra each is enough, and it moves a client from just below their ideal to just above it. Only clients who lost something should get one. Taking the largest remainders first makes sure of that, and it's called the **largest remainder method**.

It costs O(n log n) for n clients, whatever the size of the fill.

**Use integers.** `shares * weight` is at most 10^6 x 10^4 = 10^10. That's fine in 64 bits, and too big for an `int`. Doubles would mostly work, until a remainder that should be 0 comes out as 0.9999.

**Say it aloud:** "I'll round everyone down, so I can't give out too many. What's left is fewer than one each, so I give single shares to the largest remainders."

**Follow-up: does it matter who gets the odd share?** Not for one fill. Over a whole day it might, which is worth raising now.
