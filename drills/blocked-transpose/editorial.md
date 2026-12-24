In the simple loop, `in` is read along its rows, but `out` is written down its columns. Each write lands on a new line. With 2048 rows of 8 bytes, the writes are 16 KiB apart, so they also fall in the same few cache sets, and the lines are evicted before the next pass can use their other 7 slots.

A tile fixes that. An 8 x 8 tile of doubles touches at most 16 lines of each matrix, and uses every element that it loads. All of the lines stay in L1 while the tile is being copied.

The tile size isn't critical. The usual bugs are at the edges: the last tile in each direction may be partial, and the row stride of `out` is `rows`, not `cols`.

**Say it aloud:** "One side always has a bad stride, so I'll work in tiles that are small enough for both sides to stay in L1."
