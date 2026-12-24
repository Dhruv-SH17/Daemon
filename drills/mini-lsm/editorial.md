Look in the memory table first, then in the runs from **newest to oldest**, and stop at the first entry for the key. If it's a tombstone, the answer is "nothing", and you must not carry on to older runs.

A tombstone is needed because runs never change. It can only be dropped when no older run could still hold the key. Here `compact` merges every run, so that's always true. A real database merges a few runs at a time and has to check.

The costs pull against each other:

| | Effect of more runs |
|---|---|
| Write | Cheaper: less merging |
| Read | Dearer: more places to look |
| Space | Dearer: old versions pile up |

Real systems add a write-ahead log, so that the memory table survives a crash, and a **Bloom filter** for each run, a small summary that can say "definitely not here". That saves most of the useless searches.
