## Task

Write the two central steps of EEVDF ("earliest eligible virtual deadline first"), the scheduler for normal tasks in Linux since version 6.6.

```cpp
struct Task {
    int id;
    std::int64_t weight;    // 1024 is an ordinary task. At most 100,000
    std::int64_t vruntime;  // CPU time received, scaled by weight
    std::int64_t deadline;  // virtual deadline, in the same units
};

int pick(const std::vector<Task>& tasks);
void charge(Task& task, std::int64_t ran_ns, std::int64_t slice_ns);
```

## Requirements

**`pick`** returns the `id` of the task to run next. There's at least one task, and at most 1,000.

- The average is the sum of `weight * vruntime`, divided by the sum of `weight`.
- A task is **eligible** if its `vruntime` is less than or equal to the exact average. It hasn't yet had more than its share.
- Among eligible tasks, pick the earliest `deadline`. If deadlines are equal, pick the lowest `id`.
- A `vruntime` can be as large as 2<sup>62</sup>, but they're all within 10<sup>10</sup> of each other. Nothing may overflow, and nothing may be rounded.

**`charge`** records that a task ran for `ran_ns`.

- Add `ran_ns * 1024 / weight` to `vruntime`, rounding down.
- If `vruntime` has then reached `deadline`, the task has used its slice. Set `deadline` to the new `vruntime` plus `slice_ns * 1024 / weight`, rounding down.
- Both times are at most 10<sup>12</sup>.

## Example

```cpp
std::vector<Task> t{{1, 1024, 0, 300}, {2, 1024, 100, 150}, {3, 1024, 50, 200}};
pick(t);  // 3. The average is 50, so task 2 isn't eligible, and 200 beats 300

Task a{1, 2048, 0, 1000};
charge(a, 2000, 3000);  // vruntime 1000, deadline 1000 + 1500 = 2500
```
