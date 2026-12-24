## Prerequisites

**What you should already know**

- How to store a directed graph as a list of neighbours
- What a topological order is: every item comes after the items it depends on

**What to study first**

- In Daemon: the lessons on [graphs](/learn/graphs) and [dynamic programming](/learn/dynamic-programming)
- The version without durations (LeetCode 210)

## Task

Before the market opens, a trading system goes through stages such as loading reference data, connecting to feeds and warming caches. Each takes a known time. Independent stages run at the same time. Work out how soon everything can be finished, and which chain of stages is holding it up.

```cpp
struct Dependency {
    int before;
    int after;  // can only start once `before` has finished
};

struct Schedule {
    std::int64_t finish;              // when the last stage ends
    std::vector<std::int64_t> start;  // the earliest start of each stage
    std::vector<int> critical;        // a chain of stages that sets the finish time
};

Schedule plan(const std::vector<std::int64_t>& duration, const std::vector<Dependency>& deps);
```

## Requirements

- Stages are numbered from 0 to `duration.size() - 1`. The clock starts at 0, and any number of stages can run at once.
- `start[i]` is the earliest possible start of stage i.
- `critical` is a list of stages where the first starts at 0, the last ends at `finish`, and each one depends directly on the one before it and starts at the moment that one ends. If several chains fit, any of them is accepted.
- With no stages, return `{0, {}, {}}`.
- Throw `std::invalid_argument` if the dependencies contain a cycle. A stage that depends on itself is a cycle.
- O(stages + dependencies) time.

## Constraints

- Up to 200,000 stages and 400,000 dependencies. The same one can be listed more than once.
- Durations are from 0 to 10^9.
- Chains can be 200,000 stages long, so deep recursion may overflow the stack.

## Example

```cpp
// Reference data (5) must load before feeds (3) and risk (7). Orders (2) need both.
plan({5, 3, 7, 2}, {{0, 1}, {0, 2}, {1, 3}, {2, 3}});
// finish 14, start {0, 5, 5, 12}, critical {0, 2, 3}
```

## Why this matters

The critical path tells you what's worth speeding up: making any other stage faster changes nothing. The same calculation gives the latency of a chain of instructions in a CPU, the shortest possible build, and the best speed-up of a parallel task graph.
