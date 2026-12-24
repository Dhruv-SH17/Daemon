The page's home is decided once, by the first access, and every later access is judged against it. Run the common mistake through this simulator: one thread on node 0 fills a large array, then threads on both nodes read it. Half of all the reads are remote, and node 0's memory does all the work.

The fix is to have each worker initialise the part that it will use. Pin the threads first, or they may move after touching their pages.

The fallback is real behaviour as well. By default, when a node runs out, Linux takes memory from another node instead of failing, so a program can silently become slower. `numactl --membind` fails instead.

**Say it aloud:** "malloc only reserves addresses. The page goes to the node of whichever thread touches it first."
