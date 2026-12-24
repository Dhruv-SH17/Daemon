A graph is a set of **nodes** joined by **edges**. The hard part is often noticing that you have one: grids, dependencies, currencies and network links all count. After that, choosing the algorithm is nearly mechanical.

## Choosing

| Question | Use | Cost for V nodes, E edges |
|---|---|---|
| Fewest steps, all edges equal | Breadth-first search (BFS) | O(V + E) |
| What can I reach? | BFS or depth-first search | O(V + E) |
| Lowest total cost, none negative | Dijkstra | O((V + E) log V) |
| Some costs negative, or find a negative cycle | Bellman-Ford | O(V x E) |
| Every pair, V up to about 400 | Floyd-Warshall | O(V^3) |
| An order that respects dependencies | Topological sort | O(V + E) |
| Are these connected, as edges are added? | Union-find | nearly O(1) each |

Store edges as an **adjacency list**, a vector of neighbours for each node:

```cpp
using Graph = std::vector<std::vector<std::pair<int, long long>>>;  // to, cost
```

## Breadth-first search

Use a queue. Mark a node when you **add** it, not when you remove it.

```cpp
std::vector<int> steps_from(const Graph& g, int source) {
    std::vector<int> dist(g.size(), -1);  // -1 also means "not seen"
    std::queue<int> q;
    dist[source] = 0;
    q.push(source);
    while (!q.empty()) {
        const int v = q.front();
        q.pop();
        for (auto [to, cost] : g[v])
            if (dist[to] < 0) dist[to] = dist[v] + 1, q.push(to);
    }
    return dist;
}
```

## Dijkstra

The same shape, with a min-heap in place of the queue. The nearest unfinished node is final, because no cost is negative.

```cpp
std::vector<long long> costs_from(const Graph& g, int source) {
    std::vector<long long> dist(g.size(), LLONG_MAX);
    std::priority_queue<std::pair<long long, int>, std::vector<std::pair<long long, int>>, std::greater<>> heap;
    dist[source] = 0;
    heap.emplace(0, source);
    while (!heap.empty()) {
        const auto [d, v] = heap.top();
        heap.pop();
        if (d != dist[v]) continue;  // a stale entry
        for (auto [to, cost] : g[v])
            if (d + cost < dist[to]) heap.emplace(dist[to] = d + cost, to);
    }
    return dist;
}
```

If the best route also depends on something else, such as budget left, make the state a pair: (node, budget used).

**Bellman-Ford** relaxes every edge V - 1 times. If anything still improves in one more round, there's a negative cycle. With weights of `-log(rate)`, that's a currency arbitrage.

## Topological sort

Count each node's incoming edges. Queue those with none. When a node leaves the queue, reduce its neighbours' counts, and queue any that reach 0. If fewer than V nodes come out, there's a **cycle**.

## Union-find

Each group is a tree, named by its root.

```cpp
struct Groups {
    std::vector<int> parent, size;
    explicit Groups(int n) : parent(n), size(n, 1) { std::iota(parent.begin(), parent.end(), 0); }
    int root(int x) {
        while (parent[x] != x) x = parent[x] = parent[parent[x]];  // shortens the path
        return x;
    }
    bool join(int a, int b) {
        a = root(a), b = root(b);
        if (a == b) return false;
        if (size[a] < size[b]) std::swap(a, b);
        parent[b] = a;
        size[a] += size[b];
        return true;
    }
};
```

## Common mistakes

- **Dijkstra with negative costs.** It can give wrong answers without any warning.
- **Leaving out the stale check.** The answer is right, but busy nodes are scanned many times.
- **Joining a and b instead of their roots.**
- **Forgetting that a graph can have several separate parts**, or that edges may be one-way.
- **Deep recursion.** A path of 200,000 nodes can overflow the stack.

## In an interview

Say what the nodes and edges are, then why the algorithm fits: "Edges have different, non-negative costs, so Dijkstra." Be ready to explain why it's right: "When a node leaves the heap, any other route to it would go through something at least as far away."
