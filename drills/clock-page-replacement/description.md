## Task

Keep the most useful pages in a fixed number of frames, using the clock algorithm. It's a cheap approximation of LRU: the hardware sets one "referenced" bit when a page is used, and nothing is moved on a hit.

```cpp
class ClockCache {
public:
    explicit ClockCache(int frames);  // at least 1
    int access(int page);             // page is 0 or more
};
```

`access` returns -1 if the page was already present, -2 if it was loaded into an empty frame, or the number of the page that was evicted to make room.

## Requirements

- On a hit, set the page's referenced bit. The hand doesn't move.
- On a miss with an empty frame, load the page into the empty frame with the lowest index. The hand doesn't move.
- On a miss with no empty frame, look at the frame under the hand. While its bit is set, clear the bit and move the hand on one frame, wrapping at the end. Then replace the page there, and move the hand on one more.
- A newly loaded page has its bit set. The hand starts at frame 0.
- `access` must be O(1) on a hit, on average.

## Example

With 3 frames:

```cpp
access(1), access(2), access(3);  // -2, -2, -2
access(4);  // 1: every bit was set, so the hand goes all the way round
access(2);  // -1: sets its bit again
access(5);  // 3: page 2 gets a second chance, and page 3 has a clear bit
```
