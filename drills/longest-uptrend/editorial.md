The O(n^2) version is worth saying first: `len[i] = 1 + max(len[j])` over earlier `j` with a lower price.

To speed it up, notice that among all rises of the same length, the one with the **lowest final price** is the easiest to extend. Keep just that price for each length. These final prices strictly increase with length, so binary search applies. Each new price either extends the longest rise or improves one of the entries.

`ends` isn't itself an answer. After `{2, 5, 1}` it holds `{1, 5}`, which never occurred in that order. Its **length** is right. To recover the ticks, store each one's predecessor.

`lower_bound` gives a strict rise. `upper_bound` would allow equal prices.

**Complexity:** O(n log n) time, O(n) space.
