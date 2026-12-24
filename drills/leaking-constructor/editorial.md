An object's lifetime starts when its constructor finishes. If the constructor throws, there's no object, so `~Session` never runs. But members and base classes that were already constructed **are** destroyed, in reverse order.

So give each resource its own small owner, and let the language do the work. `Session` then needs no destructor at all. The members' declaration order fixes both the opening order and the closing order.

A `try` block around the second `connect` also works, but it needs another nested block for each new resource. The usual rule is one resource per class.

**Say it aloud:** "The destructor of a half-built object doesn't run, but the destructors of its finished members do."
