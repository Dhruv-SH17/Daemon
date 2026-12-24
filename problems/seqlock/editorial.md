## Approach

The writer makes the sequence number odd, writes the data, then makes it even again. A reader accepts its copy only if it saw the same even number before and after.

The hard part is saying this in C++ without a data race. The payload is written while readers may be copying it, so it must be made of atomics. A `Quote` is 32 bytes with no padding, so `std::bit_cast` turns it into four 64-bit words, each stored in a `std::atomic`. The words can still be torn relative to each other. The sequence number deals with that.

## Memory ordering

The usual version uses relaxed words and two fences. Without fences, the ordering moves onto the words:

| Operation | Order | Why |
|---|---|---|
| Writer: `seq = s + 1` | relaxed | The release stores that follow it carry it |
| Writer: each word | **release** | A reader that sees this word also sees `s + 1` |
| Writer: `seq = s + 2` | release | A reader that sees this number sees all the words |
| Reader: first load of `seq` | acquire | Pairs with `s + 2` |
| Reader: each word | **acquire** | Pairs with the word's release, and keeps the second check after it |
| Reader: second load of `seq` | relaxed | The acquire loads before it already order it |

Why is this enough? Suppose the reader first sees the even number `s`, and both checks agree.

1. **No word is too old.** The first load synchronises with the store of `s`. So all the words of that write, and earlier ones, happened before the reader's loads of them. Each load returns that value or a newer one.
2. **No word is too new.** Suppose one word came from a later write. That write first set the number to at least `s + 1`, then released the word. The reader acquired the word, so the store of `s + 1` happened before the second check. The second check must then return at least `s + 1`, and the reader rejects the copy.

So every word comes from the same write.

On x86, release stores and acquire loads are ordinary `mov` instructions, so all of this costs no more than relaxed atomics. On ARM they become `stlr` and `ldar` (or `ldapr`), which cost a little more. There, one fence may be cheaper than ordering every word.

## Tempting mistakes

- **Relaxed words with an acquire on the second load of `seq`.** An acquire load stops *later* operations from moving before it. It does nothing about earlier ones. The word loads could still happen after the check, and a torn copy would pass.
- **Relaxed words with a release on `s + 1`.** This has the same problem on the writer's side. Release orders what comes *before* the store. The words could become visible before the odd number.
- **Copying a plain struct.** This is a data race, so it's undefined behaviour even if you discard the result.

The judge can't detect the first two. On x86 the hardware keeps loads in order and stores in order, and ThreadSanitizer doesn't simulate weak memory. It does catch versions in which nothing synchronises, because the reader then races on data the writer prepared before the store.

## Complexity

A store does six stores and one load, and never waits. An undisturbed load does six loads. Readers keep the cache lines shared, so they don't slow each other down. On our Zen 5 laptop, with three readers and a store every microsecond, a load took about 10 ns, against 140 to 230 ns with a `std::shared_mutex`. Even a shared lock has to write to the lock's cache line.

Readers aren't guaranteed to finish. If stores come back to back, a reader can retry for a long time.

## Follow-up questions

- **How would you write it with fences?** Writer: relaxed store of `s + 1`, `atomic_thread_fence(release)`, relaxed words, release store of `s + 2`. Reader: acquire load of `seq`, relaxed words, `atomic_thread_fence(acquire)`, relaxed load of `seq`.
- **What about several writers?** They need to exclude each other. Use a lock among writers, or a compare-and-swap that moves `seq` from even to odd.
- **What types can it hold?** Trivially copyable ones. A torn copy of a `std::string` could hold a bad pointer before you get the chance to reject it.
- **What if the sequence number wraps?** A reader would have to stall for exactly a full cycle to be fooled. With 64 bits that's not a practical concern. With 32 bits and a fast writer it takes minutes, which is worth a thought.
- **What if the writer dies halfway through?** The number stays odd and readers spin forever. This matters if the seqlock is in memory shared between processes, so readers there need a retry limit.
- **When is a queue better?** When readers need every update. A seqlock only gives the latest.
