The interesting part is `require`. It must leave the test from any depth, and only an exception does that while still running destructors. GoogleTest's `ASSERT_*` macros use a plain `return` instead, so in a helper function they only leave the helper. That surprises people, and `ASSERT_NO_FATAL_FAILURE` exists because of it.

The type that's thrown is private, and isn't a `std::exception`, so code under test that catches `std::exception` can't swallow it. The runner catches it first, because the failure has already been recorded.

Each test runs inside its own `try`, so one failure can't hide the rest. The judge behind this site goes further and starts a process for each test, which also survives a crash.

**Say it aloud:** "I use `EXPECT` by default, so that one run tells me everything that's wrong. I use `ASSERT` when the next line would crash without it, such as a null check."
