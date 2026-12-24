At every moment, each of the three buffers has one owner: the writer, the reader, or the middle. Both sides only ever **swap** their own buffer with the middle one, so no buffer is written while someone reads it.

Both exchanges need `acq_rel`, because each does two jobs. The writer's releases the new value, and acquires the returned buffer, so that the reader's last copy from it has finished. The reader's is the mirror image.

The first load in `read` can be relaxed. It only decides whether to try, and the exchange does the synchronising.

With two buffers, one side would have to wait or retry when the other is slow. Compare the alternatives for "latest value":

| | Writer | Reader | Readers |
|---|---|---|---|
| Triple buffer | wait-free | wait-free | one |
| [Seqlock](/problems/seqlock) | wait-free with one writer | retries during writes | many |
| Mutex | may block | may block | many |

**Say it aloud:** "Each side owns a buffer and swaps it for the middle one with a single exchange, so both are wait-free, whatever the other does."
