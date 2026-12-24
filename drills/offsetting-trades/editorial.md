For each trade there's only one quantity that could offset it, so turn the search into a lookup. Keep a map from quantity to the latest index where it was seen.

Order matters. Looking up first and storing second means that a zero can't match itself. Overwriting the stored index gives the most recent partner.

**Complexity:** O(n) expected time and O(n) space. The sorted alternative, with two pointers, takes O(n log n) and loses the original positions unless you carry them along.

**Say it aloud:** "I'm trading memory for time: instead of searching for the partner, I remember everything I've seen and look it up."
