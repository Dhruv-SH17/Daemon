The last answer kept two numbers for one pair. The tempting step is to keep two numbers for every pair. But most pairs never spoke, and that would answer "no limit" for all of them.

**Combine what you know.** If 1 is at most 30 ahead of 0, and 2 is at most 5 ahead of 1, then 2 is at most 35 ahead of 0. Limits along a chain add up. Several chains may join the same two machines, and each gives a true limit, so the smallest total wins.

Say that again with other words: directed edges, costs that add up along a route, and the cheapest route wins. That's a **shortest path**. Machine numbers are nodes, and a message from a to b is an edge with cost `received - sent`. The highest gap from a to b is the shortest path from a to b. The lowest is the shortest path from b to a, with its sign turned round.

This also matters for machines that did speak. A route through a third machine can give a tighter limit than their own messages.

**Which algorithm?** Costs can be negative, because clocks differ, so plain Dijkstra is out. Every pair is wanted, and n is at most 200, so Floyd-Warshall fits: O(n^3) is 8 million steps, once, and each `gap` is then O(1). Messages between the same two machines collapse to the smallest first.

**Contradictions.** With two machines, you compared the lowest with the highest. With more, every pair can look fine while the group is impossible: 1 is behind 0, 2 is behind 1, and 0 is behind 2. Follow that loop, and 0 is behind itself. In graph terms, it's a loop with a total below zero. Floyd-Warshall shows it as a negative number from some machine to itself.

**Is it the tightest?** Yes. If no loop is negative, fix machine a's clock at 0 and set every other machine that a can reach to its shortest path from a. Every limit then holds, because no edge can improve a shortest path. (A machine that a can't reach can be put far enough ahead to break nothing.) So the highest value really can happen, and nothing above it can.

**Two ways to overflow**

- *No limit as a huge number.* `INT64_MAX + 5` is undefined behaviour. A smaller number, such as a quarter of that, doesn't crash. But then "no limit" plus -20 is a little below "no limit", and gets reported as a real one. Test for it before adding.
- *Carrying on after a contradiction.* The algorithm uses its own results, so in a negative loop the numbers can double or triple with each machine. With every machine contradicting every other, they overflow within about ten rounds. Check after each round and stop. Before the round that finds the loop, every value is the total of a route that visits no machine twice, which is under 200 days in nanoseconds, about 1.7 x 10^16. That round can at most double it.

**Another way.** Run Bellman-Ford once to find contradictions. Its results can be used to shift every cost so that none is negative, and then Dijkstra works from each machine (Johnson's algorithm). It's better when there are thousands of machines and few of them talk.

**Follow-up: which messages are to blame?** Store the previous machine on each best route. When a machine gets a negative route to itself, walk back round the loop and report its messages. At least one of them is wrong, but the log can't tell you which.
