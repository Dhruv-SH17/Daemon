One pass over the set does everything: it looks for the line, and remembers the way with the oldest use in case it isn't there. Using time 0 for "empty" means that empty ways are chosen first without another branch.

With 8 to 16 ways, scanning beats any clever structure. Hardware compares all the ways at once, and most real caches only approximate LRU, since exact ordering takes too many bits.

The dirty bit has two traps. A read hit mustn't clear it, and a newly loaded line mustn't inherit it from the line it replaced.

**Follow-up:** How would you make the replacement policy a template parameter? Give it `on_use(set, way)` and `victim(set)`, and move the timestamps into it.
