The next message must be the front of one of the feeds. A min-heap with one entry per feed finds it in O(log k), and the feed it came from then supplies its next message.

Putting the feed index second in the tuple settles ties. `std::priority_queue` is a max-heap by default, so it needs `std::greater`.

**Complexity:** O(N log k) time, and O(k) space besides the output.

Joining everything and sorting is O(N log N) and reads all the data first. The heap works on **streams**: it only needs the front of each feed, so it also merges files too large for memory.

**Say it aloud:** "The heap holds one candidate per feed, so it never has more than k entries."
