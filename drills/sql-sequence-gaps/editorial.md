Every gap lies between two neighbours that did arrive. `lead` puts each number beside the next one, so a gap is any pair that differs by more than 1.

For the last number on a channel, `lead` gives NULL. The test isn't true for NULL, so the row drops out, which is what we want here.

Without `PARTITION BY channel`, the last number of one channel is compared with the first of the next.

`lag` and `lead` replace most joins of a table to itself, such as `ON b.seq = a.seq + 1`. They read the table once.
