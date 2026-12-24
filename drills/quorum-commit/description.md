## Task

A Raft leader knows how far each node's log matches its own. An entry is **committed**, and safe to act on, once a majority stores it. Write the function that the leader calls after each acknowledgement.

```cpp
std::uint64_t advance_commit(const std::vector<std::uint64_t>& match,
                             const std::vector<std::uint64_t>& log_terms,
                             std::uint64_t current_term,
                             std::uint64_t commit);
```

- `match` has one value for each node, **including the leader**: the index of the last entry known to be stored there. Log indexes start at 1, and 0 means none.
- `log_terms[i - 1]` is the term in which entry `i` was created. Terms never decrease along the log, and never exceed `current_term`.
- `commit` is the current commit index.

## Requirements

- Return the largest index `n` such that `n > commit`, a **strict majority** of nodes has `match >= n`, and entry `n` was created in `current_term`.
- If there's no such index, return `commit`. The commit index never goes back.
- `match` isn't empty, and no value in it is larger than `log_terms.size()`.
- Take O(m log m) time for m nodes, however long the log is.

## Example

```cpp
advance_commit({5, 3, 4, 1, 1}, {1, 1, 2, 2, 2}, 2, 1);   // 3: three of the five nodes hold entry 3
advance_commit({5, 2, 2, 1, 1}, {1, 1, 2, 2, 2}, 2, 1);   // 1: entry 2 is from an old term
```
