You don't need to simulate five stages. Instructions never overtake each other, so the EX cycle of each one fixes everything else. For each register, keep the first cycle in which it can be used, and let each instruction wait for the latest of its inputs.

| Producer, then consumer right after it | Stalls without forwarding | With forwarding |
|---|---|---|
| ALU result | 2 | 0 |
| Load result | 2 | 1 |

The remaining stall is the **load-use hazard**. Forwarding can't remove it, because the data isn't back from memory when the next instruction wants to execute. A compiler hides it by moving an unrelated instruction in between.

This table, called a **scoreboard**, is also how real in-order cores decide when to issue.
