Start from what's possible. You can't have 10^18 characters, but you can have sixty edits, and they say everything about the document. So keep the edits. The question is how to read one character from them.

**Going forwards doesn't help.** After the first few edits you don't yet know which characters matter, so you'd have to follow all of them.

**Going backwards does**, because you follow only one. Say that you want position `k` after the last edit, which put `length` characters at `to`. There are three cases:

```text
before:   [ . . . . . | . . . . . ]
after:    [ . . . . . | N N N | . . . . . ]
                      to      to + length

k < to                  it hasn't moved:  same k
k >= to + length        it was pushed:    k - length
in between              it's new:         typed here, or copied from  from + (k - to)
```

Each case gives either the answer or a position in the document one edit earlier. That's the same question with one edit fewer. Repeat, and you must end at some typed text, because every character was typed once.

Reading takes one step for each edit, and memory is one small record for each edit plus the typed text. The length of the document appears only as a number.

**Fixes that don't go far enough**

- **A list of pieces**, each pointing at typed text, is how many editors work, and it saves memory when people type. But copying the whole document copies the whole list, so the list doubles too.
- **Only building the part near `k`.** The part you need can come from anywhere, through many copies, so you'd need the same backwards reasoning to find it.

**Check the edges by hand** with an edit that puts 3 characters at position 10. Position 9 hasn't moved. Positions 10 to 12 are new. Position 13 was 10. Most mistakes here are off by one.

**Say it aloud:** "I don't need the document, only the history of one character. I'll start from where it is now, and undo the edits one at a time."

**Follow-up: what if there are millions of reads?** O(edits) for each may be too slow. You could keep the text as a balanced tree of pieces in which parts can be shared, so that pasting a copy points at the same nodes instead of repeating them. Then both edits and reads take about O(log n) steps, where n is the length of the document (about 60 for 10^18 characters), for a lot more code.
