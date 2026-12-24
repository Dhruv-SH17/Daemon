Hash servers and keys onto the same circle of numbers. A key belongs to the first server point at or after it, and wraps to the smallest point if there's none. A new server takes over only the arcs just before its points, so with `n` servers about 1/n of the keys move. With the modulo approach, nearly all of them do.

One point per server gives very uneven arcs. Several hundred **virtual nodes** each average that out, and they spread a failed server's load over all the others instead of dumping it on one neighbour.

A `std::map` is easy to write. A sorted vector of points is faster to search, and membership changes are rare enough to rebuild it.

In trading, sharding by symbol is common because orders for one symbol must be handled in sequence. The mapping is often a fixed table that's published each morning, because volume is so skewed: hashing balances the number of symbols, not the load.
