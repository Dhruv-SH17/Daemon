One hash map per prefix length turns "longest match" into "first hit, starting from 32". A lookup does at most 33 probes, whatever the number of routes, and skipping empty lengths brings that close to the number of lengths in use.

The other standard answer is a **binary trie**: each node has a child for bit 0 and one for bit 1, and may hold a port. Walk down the address and remember the last port you passed. It's also at most 32 steps, but each is likely to be a cache miss.

Real devices go further:

- Switches use **TCAM**, memory that compares the address with every entry at once. It's fast, but costly and limited in size.
- Software routers use wide tables. DPDK's LPM library looks up the first 24 bits in one large array, so most lookups need a single memory access. Only longer prefixes need a second.

**Say it aloud:** "The most specific route wins, so I search from the longest prefix down and stop at the first hit. The default route is just a /0."
