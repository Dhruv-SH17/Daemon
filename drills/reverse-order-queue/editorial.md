Move nodes one at a time from the front of the old list to the front of a new one. `reversed` is the part that's done, and `head` is the part that isn't. Together they always hold every node.

The order of the four lines matters. Overwriting `head->next` before saving it loses the rest of the list. The null at the end comes free, because `reversed` starts as null.

**Say it aloud:** "Save next, point back, move both along."
