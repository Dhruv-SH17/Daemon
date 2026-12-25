The fake does two things: it **plays back** the replies that a test needs, and it **records** what it was sent. Between them, those cover both directions of the conversation. Each test is then three lines: the script, the call, and what should have happened.

What each kind of check is for:

- **The return value** catches a sender that reports success when it ran out of attempts.
- **The list of sent ids** catches too many attempts, too few, and a retry under a new id, which could buy twice.
- **A second order through the same sender** catches state that's left over from the first.

When the script runs out, the fake accepts. If it threw or indexed past the end, a broken sender would crash the test instead of failing a check with a name.

A mock library such as gMock can do the same with `EXPECT_CALL(...).Times(3)`. For an interface this small, a fake written by hand is easier to read, and it doesn't break when harmless details change.

**Say it aloud:** "I put an interface at the edge of the system and test against a scripted fake, because the failures I care about are the ones a real exchange won't produce on demand."
