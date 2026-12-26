**Start from what you have.** Part 2 solves the problem for one difference: a count, an XOR of ids, and a check. With several differences they're all mixed together in the same three numbers. So don't let them all share.

**Split the ids into groups.** Keep an array of part 2 summaries. Call each one a **cell**. A hash of the id says which cell it goes in, so both servers put the same id in the same place, without talking. Compare cell by cell: shared trades cancel as before, and each cell that has exactly one difference gives it up.

The trouble is cells with two. 50 differences make 1,225 pairs, and with 256 cells each pair shares one with a chance of 1/256. That's about 5 clashes, so this nearly always fails. To make a clash rare you'd need more than 100,000 cells. More room isn't the answer.

**Give each id several chances.** Put every id in 4 cells, not 1: one in each of 4 rows, chosen by 4 different hashes. Now an id is stuck only if it has company in all 4. But the real gain is what comes next.

Say that A is alone in a cell, and also shares a cell with B:

```
cell 1: A        cell 2: A + B       cell 3: B + C
```

Cell 1 gives you A. You now know A, so you can work out its other cells, and **take it out** of them. Cell 2 now holds only B. Read B, take it out of cell 3, and there's C. Each id you find can free another. This is called peeling, and the structure is known as an invertible Bloom lookup table.

**The algorithm**

1. Subtract the other server's cells from yours: subtract the counts, XOR the rest. What's left describes the differences only.
2. Find a cell with one id: its count is 1 or -1, and its check equals `mix` of its id. A count of 1 means only here, and -1 only there.
3. Note the id, and take it out of all its cells.
4. Repeat until no cell has exactly one.
5. If every cell is empty, the list is complete. If not, return `std::nullopt`.

**The check matters more now.** A cell with two ids from here and one from there has a count of 1. Without the check you'd read a made-up id, take it out of cells it was never in, and spoil everything after it.

**The last step matters too.** When peeling gets stuck, you have some correct ids, and it's tempting to return them. But the caller would believe that was everything.

**How big?** Work it out aloud. The commonest way to get stuck is two ids that share all of their cells. With 4 rows of 64, that's 1 in 64^4, or about 17 million, for each pair. There are 1,225 pairs, so it fails about 7 times in 100,000. A cell is 24 bytes, so 256 cells take 6 KB, inside the 8 KB allowed.

| Design, within 8 KB | Two ids stuck together, for 50 differences |
|---|---|
| 1 row of 256 | about 5 pairs every time |
| 2 rows of 170 | about 4 in 100 |
| 3 rows of 113 | about 8 in 10,000 |
| 4 rows of 64 | about 7 in 100,000 |

More rows help at first, but each id then fills more cells, and in the end none are left with one id. With 4 rows, peeling breaks down when there are more than about 0.77 differences for each cell. That's nearly 200 here, so 50 is far from the edge.

Both servers must choose the same cells, so the hash can't use a random seed from when the program starts. And the hash that chooses the cell should differ from the one used as the check, or the two would fail together.

**Costs.** `add` and `remove` touch 4 cells. `differences` scans all the cells again each time a pass finds something. That's a few passes in practice, and at worst one for each difference. A list of cells to recheck would avoid the rescans. The size depends on how many **differences** you expect, and not on how many trades there are.

**Another way.** Treat the ids as roots of a polynomial. Each server sends the value of its polynomial at about 50 agreed points. Dividing the two cancels the shared roots, and solving for the rest gives the differences. It needs only a few hundred bytes, and it never gets stuck. But it needs arithmetic modulo a large prime, and much more code. Mention it, and choose the cells.

**Follow-up: what if there are 5,000 differences one day?** First send a small estimate of how many there are. For example, keep a summary of every id, one of about half of them, one of a quarter, and so on, chosen by hash. The smallest samples can still be listed, and tell you roughly how many differences there are in total. Then build a summary of the right size. Or send the summary a piece at a time, and stop when it can be worked out.
