Turning a price into an index is one subtraction, so a change at any price touches one array element. Neighbouring prices are neighbours in memory, and the active part of the book sits in a few cache lines.

The only work left is the best price. Adding can improve it, which is one comparison. Removing only matters when it empties the best level. Then you scan away from the spread until you find a level that isn't empty.

That scan is short in a liquid market and long in a thin one. A [level bitmap](/problems/bit-toolkit) fixes it: one bit per price, searched 64 at a time.

The limitation is the range. Real systems centre the array on the current price, and either move the window or send prices far from the market to a slower structure, such as a map.

**Say it aloud:** "For a liquid product with a narrow active range I index by tick. I'd ask about the tick size and the daily price range before I committed to it."
