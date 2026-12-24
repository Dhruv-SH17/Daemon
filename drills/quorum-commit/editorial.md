Sort the match indexes from high to low. The value at position `size / 2` has been reached by `size / 2 + 1` nodes, which is a strict majority for odd and even sizes. If you sort from low to high instead, the position is `(size - 1) / 2`. Mixing those up commits entries on only half of a four-node cluster.

The term check is the part of Raft that people forget. An entry from an earlier term can be on a majority and **still be overwritten** by a later leader, so counting copies isn't enough for it. Once an entry from the current term is committed, everything before it is committed too.

The time doesn't depend on the log, because terms never decrease: if the majority index isn't from the current term, no smaller one is either.

**Say it aloud:** "Any two majorities share at least one node, so a new leader can't win an election without a vote from someone who has the committed entry."
