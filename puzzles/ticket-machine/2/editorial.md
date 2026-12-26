The list of a million million tickets would need 8 TB. But look at what's in it. Place 0 holds ticket 0, place 1 holds ticket 1, and so on. Nobody needs to write that down.

Now follow your own method for one draw. It picks place 700, hands out ticket 700, and moves the last ticket into the gap. One place has changed. All the others are still what you'd expect.

So keep the method, and pretend that the list exists:

```
at(place) = what the map says, or the place's own number if the map says nothing
```

A draw writes one entry at most, so after k draws the map has at most k entries. That's about 40 bytes for each ticket drawn, whatever `n` is.

**The mistake that nearly everyone makes** is to write `moved[place] = last`. The last *place* may have been changed by an earlier draw, so you need the ticket that it holds *now*: `moved[place] = at(last)`. With the short version, some ticket comes out twice, and another never does. A huge roll hides this. A roll of 5 shows it at once, so test the small sizes.

You can also erase the entry for the last place, since nobody will look there again. Then the map shrinks again near the end of the roll.

**Why not remember what went out?** Pick any number, and pick again if it has gone. For a few thousand out of 10^12, that hardly ever repeats, and it's a good answer if you say so. But small rolls get drawn to the end, and there it crawls.

**Say it aloud:** "I only store how the list differs from what I could work out."

**Follow-up: where else does this idea appear?** In copy-on-write memory, where pages are shared until somebody changes one, and in sparse files, where long runs of zeros aren't stored.
