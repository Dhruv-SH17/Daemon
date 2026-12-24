Move `slow` one step and `fast` two. If the list ends, `fast` finds the end. If there's a loop, `fast` gains one step per turn on `slow` once both are inside, so it can't jump over it, and they meet.

**Why the second phase works.** Say the loop starts `a` steps from the head, and they meet `b` steps into it. `slow` has taken `a + b` steps and `fast` twice that. The extra `a + b` steps must be a whole number of laps. So walking `a` more steps from the meeting point also completes whole laps and lands on the start of the loop. A pointer from the head gets there in `a` steps as well.

This is Floyd's cycle detection. A hash set of visited nodes is simpler, but uses O(n) memory.

**Say it aloud:** "Fast has walked twice as far, and the difference is whole laps, so head and meeting point are the same distance from the start."
