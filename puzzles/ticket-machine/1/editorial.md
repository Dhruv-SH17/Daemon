Start with a machine that can't go wrong: write out all the tickets, mix them up, and hand them out from one end. Shuffling once at the start is a good answer. So is mixing as you go:

1. Pick a random place among the tickets that are left.
2. Hand out the ticket there.
3. Move the last ticket into the gap, and make the list one shorter.

This is called a **Fisher-Yates shuffle**. Each draw is O(1), because nothing has to move along. It's also fair: each draw picks evenly from exactly the tickets that remain.

**What to avoid.** "Pick any number, and pick again if it's gone" is right but slows down. When one ticket is left out of a million, you need about a million picks to find it. Another trap is a home-made shuffle that swaps each place with *any* place, instead of one that hasn't been settled yet. It looks fine, but some orders come out more often than others.

**Say it aloud:** "I'll draw from the tickets that are left, so there's nothing to check, and I fill the gap with the last one."

**Follow-up: is every order really possible?** No. There are far more orders of a million tickets than there are 64-bit seeds. Each seed gives one order, so most orders can never come up. For a prize draw that's fine. For a casino it might not be.
