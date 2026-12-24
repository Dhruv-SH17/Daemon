At each tick you're in one of two states. Keep the most cash possible in each:

- `flat`: stay flat, or sell what you hold.
- `holding`: keep holding, or buy from flat.

This is a **state machine**, and it handles most of the "buy and sell stock" family. A cooldown adds a third state. A limit of k trades gives you k copies of these two.

Taking every rise greedily works when the fee is 0. With a fee, it pays many times for what could be one long trade: with `{1, 2, 3, 4}` and a fee of 1, it earns nothing, but one trade earns 2.

**Complexity:** O(n) time, O(1) memory.

**Say it aloud:** "The past only matters through which state I'm in and how much cash I have, so two numbers are enough."
