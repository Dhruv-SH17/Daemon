## Task

Write the follower's half of log replication in Raft.

```cpp
struct Entry { std::uint64_t term; std::string command; };

struct AppendEntries {
    std::uint64_t term;            // the leader's term
    std::uint64_t prev_index;      // index of the entry just before the new ones, or 0
    std::uint64_t prev_term;       // and its term
    std::vector<Entry> entries;    // can be empty: a heartbeat
    std::uint64_t leader_commit;   // the leader's commit index
};

class Follower {
public:
    bool append(const AppendEntries& m);   // true if accepted
    std::uint64_t term() const;
    std::uint64_t commit_index() const;
    const std::vector<Entry>& log() const; // log()[0] is the entry with index 1
};
```

## Requirements

A new follower has term 0, an empty log and commit index 0. For each message, in this order:

1. If `m.term` is less than the follower's term, return `false` and change nothing.
2. If it's greater, adopt it as the follower's term, even if step 3 then rejects the message.
3. If `prev_index` is above 0 and the log has no entry there, or that entry's term isn't `prev_term`, return `false`. The log doesn't change.
4. Compare each new entry with the one already at its index. At the first index where the **terms differ**, remove that entry and everything after it. Then add the new entries that are missing. Entries that already match stay, along with anything after them.
5. If `leader_commit` is above the commit index, set the commit index to the smaller of `leader_commit` and the index of the **last entry covered by this message**, `prev_index + entries.size()`. It never goes down.

Two entries with the same index and term are always identical.

## Example

```cpp
Follower f;
f.append({1, 0, 0, {{1, "a"}, {1, "b"}}, 0});   // true: the log is a b
f.append({1, 3, 1, {{1, "d"}}, 0});             // false: there's no entry 3
f.append({2, 1, 1, {{2, "x"}}, 2});             // true: the log is a x, and both are committed
```
