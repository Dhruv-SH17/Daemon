The check in step 3 is the heart of it. If the follower has the entry just before the new ones, with the same term, then its whole log up to there matches the leader's. That's an induction: each accepted message extended a log that already matched. After a rejection, the leader retries from an earlier index.

Two details separate a correct answer from a plausible one:

- **Only truncate on a conflict.** Networks deliver old messages late. If you always cut the log at `prev_index`, a delayed message removes entries that you've already acknowledged, and the leader may have counted them as committed.
- **Limit the commit index to what this message covers.** Entries beyond that may be left over from a dead leader. They haven't been compared yet.

A real follower must write its term and new entries to disk before it replies.
