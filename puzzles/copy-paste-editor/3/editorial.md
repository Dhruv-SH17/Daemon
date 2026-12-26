The backwards walk relied on something you may not have said aloud: the edit before this one in the list is the one it was built on. After a `go_back`, that's false. In the example, version 3 was made from version 1, and never saw version 2.

Draw it, with an arrow from each version to the one it was made from:

```text
0 <- 1 <- 2
     ^
     3 <- 4
```

It's a tree, and all the arrows point back. So let each version store one edit and **the number of the version it was made from**. Nothing is copied when someone goes back, because old versions never change. Only the current number moves.

**Then the paste from another version.** Take the new characters in version 4, "very ". Where were they before? Not in version 3 at all, but in version 2. So a version has two arrows: one to its base, and one to the version that it copied from. For a given `k`, the old three cases tell you which to follow:

- outside the pasted part: go to the base, with `k` shifted if it was pushed;
- inside it: go to the source, at `from + (k - to)`;
- typed here: that's the answer.

You follow one arrow at each step, never both, so it's still a single walk. It ends because every arrow points at a lower number. An ordinary `copy` needs no code of its own, because its source is the current version.

| Operation | Cost |
|---|---|
| `insert`, `copy`, `copy_from` | O(1) amortised, plus the text typed |
| `go_back`, `size` | O(1) |
| `at` | one step for each version on the way, at most all of them |

**Fixes that don't go far enough**

- **Cutting the list back to the old version.** That's how a simple undo works, but it loses the versions that someone may return to.
- **Keeping a whole list of edits for each version.** Reading works, but every edit or `go_back` copies the history. With 100,000 versions that's billions of records.
- **Skipping the edits that don't belong** as you walk the list. You'd need to know which do, and that's exactly what the arrow says.

If your last answer already gave each edit a link to the document before it, this part is mostly bookkeeping. That design is called **persistent**: a change makes a new version that shares everything with the old one. It works because nothing is ever modified.

**Say it aloud:** "A version is one edit plus a pointer to what it was made from. To read a character I follow pointers back until I reach the place where it was typed."

**Follow-up: add an edit that reverses a range.** Only the mapping changes. For `k` inside the range, the character was at `from + (from + length - 1 - k)` before the edit. Nothing else in the design has to know.

**Follow-up: someone deletes a branch. When can you free its memory?** When nothing points at it: no other version is based on it or copies from it, and nobody is on it. The arrows never form a loop, so counting the references to each version is enough.
