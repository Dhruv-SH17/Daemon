Only **RAW** is a true dependency: a value really does flow from one instruction to the other. WAR and WAW are name dependencies. They exist because there are few register names, so the compiler reuses them.

Register renaming gives each write a fresh physical register, which removes WAR and WAW altogether. That's why out-of-order cores can overlap two iterations of a loop that use the same register names.

`can_swap` is the question that a compiler asks when it schedules code, before any renaming, so all three hazards count.

**Say it aloud:** "RAW is about data and must wait. WAR and WAW are about names, and renaming removes them."
