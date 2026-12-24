## Task

Simulate one CPU that shares its time between jobs with a fixed quantum.

```cpp
struct Job {
    long arrival;  // 0 or more
    long burst;    // CPU time needed, at least 1
};

std::vector<long> round_robin(const std::vector<Job>& jobs, long quantum, long switch_cost);
```

Return the time at which each job finishes, in the same order as `jobs`.

## Rules

- Ready jobs wait in a first-in, first-out queue. Jobs join it when they arrive. Those that arrive at the same moment join in index order. `jobs` may be in any order.
- The CPU takes the job at the front, and runs it for `quantum` or until it finishes, whichever is sooner.
- If a job uses its whole quantum and isn't finished, it goes to the back of the queue, **behind** any job that arrived up to and including that moment.
- If the job taken isn't the one that ran last, the CPU first spends `switch_cost` on the switch. The very first job needs no switch. Being idle in between doesn't change which job ran last. Jobs can arrive during a switch.
- If no job is ready, the CPU waits for the next arrival.
- `quantum` is at least 1, and `switch_cost` is 0 or more.

## Example

Jobs `{0, 5}` and `{1, 2}`, with a quantum of 2 and a switch cost of 1:

```
0-2   job 0 runs, 3 left      (job 1 arrived at 1, so it's ahead in the queue)
2-3   switch
3-5   job 1 runs and finishes at 5
5-6   switch
6-9   job 0 runs its last 3, with no switch between slices, and finishes at 9
```

The result is `{9, 5}`.
