A trading server often has two processors. Each has its own memory chips attached, and either can read the other's, but the far ones take longer. This is **non-uniform memory access**, or NUMA. A program that's perfect on a laptop can lose half its speed on such a server, because the data is on the wrong side.

You'll need [The memory hierarchy](/learn/memory-hierarchy), and the idea of a page from [Address translation and the TLB](/learn/virtual-memory-hardware).

## The layout

```
      node 0                                   node 1
+----------------+                       +----------------+
| cores 0 to 31  |                       | cores 32 to 63 |
| L3 cache       | <-- interconnect -->  | L3 cache       |
| memory (local) |                       | memory (local) |
| network card   |                       |                |
+----------------+                       +----------------+
```

A **node** is a group of cores with memory of its own. Usually there's one for each processor socket, though some processors can be configured as several nodes. A core reaches **local** memory directly. **Remote** memory is on another node, so the request has to cross a link between the two.

Rough figures for a two-socket server:

| | Local | Remote |
|---|---|---|
| Latency | 80 to 100 ns | 130 to 200 ns |
| Bandwidth | full | a fraction, limited by the link |

The caches of both sockets stay coherent, so your program is correct wherever the data is. NUMA only affects speed. The same goes for passing a cache line between cores: it costs about twice as much, or more, if they're on different sockets.

## Who decides where memory goes?

When you call `malloc` for a large block, you only get addresses. Linux picks a physical page when the page is **first touched**, and by default it takes one from the node of the core that touched it. This is the **first-touch policy**. The allocation doesn't matter. The first write does.

That leads to the classic bug:

```cpp
std::vector<double> prices(200'000'000);   // the main thread writes every zero
run_on_all_cores(prices);                  // threads on both nodes read it
```

The constructor of `std::vector` sets every element to zero. So the main thread touches every page, and the whole array lands on **its** node. Half of the workers then read everything from the far side, and one node's memory serves all the traffic while the other's sits idle.

The fix is to have each worker initialise its own part, with the same split that it will use later:

```cpp
auto prices = std::make_unique_for_overwrite<double[]>(n);   // C++20: no zeros written
// in worker i, already pinned to its core:
Range r = part(n, sizeof(double), workers, i);
for (std::size_t k = r.begin; k < r.end; ++k) prices[k] = 0.0;   // first touch
```

Split at page boundaries. A page lives on one node, so a page that's shared between two workers is remote for one of them. You'll write `part` in a drill.

## Pinning

First touch only helps if the threads stay where they are. The scheduler may move a thread to the other node, and its memory doesn't follow (Linux can migrate pages with automatic NUMA balancing, but that causes its own delays).

So **pin** the threads: tie each one to a core with `pthread_setaffinity_np`, before it touches its data. From the command line:

```
numactl --hardware                             shows the nodes and their distances
numactl --cpunodebind=0 --membind=0 ./app      runs on node 0, with memory from node 0 only
numactl --interleave=all ./app                 spreads the pages over all the nodes
```

**Interleaving** places the pages on the nodes in turn. No thread gets all-local memory, but no node is overloaded either. It suits a large table that every thread reads at random.

## Devices have a side too

A network card is plugged into one socket. The packets it receives arrive in that node's memory, or directly in its L3 cache. If the thread that handles them is on the other node, every packet crosses the link.

So for a low-latency path, put the card, its interrupts, the threads and their memory **all on one node**. You can see a card's node in `/sys/class/net/<name>/device/numa_node`. Many firms go further and buy single-socket servers for the critical path, which avoids the question.

## Working out the cost

The average latency is a weighted average:

```
average = local fraction * local latency + remote fraction * remote latency
```

With 90 ns local and 150 ns remote, a thread whose reads are half remote sees 120 ns, a third slower. For scans, bandwidth matters more. If all the data is on one node, both sockets share that one node's bandwidth.

## Designing for it

1. **Partition** the data so that each node works mostly on its own.
2. **Copy** small read-only tables onto each node.
3. **Batch** what has to cross, so that it crosses once.
4. If the job fits on one node, **stay on one node**.

## Common mistakes

- **Allocating in the main thread** and thinking that this decides the node, or that it doesn't matter who initialises the memory.
- **Pinning after the first touch.** The pages are already placed.
- **Reusing memory from a pool** that another node's thread touched earlier. The pages stay where they were. Keep a pool for each node.
- **Testing on a laptop.** It has one node, so the problem never shows.

## In an interview

The usual question is why a program doesn't scale from one socket to two. Say: "I'd check where the pages are. If one thread initialised everything, first touch has put it all on one node, so half the threads are remote and one memory controller does all the work. I'd pin the threads, and have each one initialise the part that it processes."

For a trading system, add: "I'd keep the network card, the hot threads and their memory on the same node."
