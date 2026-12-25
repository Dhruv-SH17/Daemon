A characterisation test doesn't ask whether the answer is right. It asks whether it's **the same**. So the old function supplies the expected values, and the only work is choosing inputs.

Read the code for its constants, not its meaning. It compares with 0, 500, 1, 5000, `'X'` and `'D'`, and divides by 1000 and 100. Take each one with its neighbours, add a few ordinary values, and try every combination. Here that's about 5,000 calls, which is instant. Combinations matter: the cap and the maker's rebate only meet in large maker orders.

Two behaviours look like bugs. A maker's fee can be negative, which is a real rebate, and an order of 0 is free although others pay at least 1. If you "fixed" either while tidying, a bill would change and nobody would know why. Keep the behaviour, write the oddity down, and change it later in its own commit.

If the old code can't be linked into the test, record its answers once in a file and compare with that. This is often called a **golden master**.

**Say it aloud:** "Before I refactor, I pin down the current behaviour, including the parts that look wrong. Changing behaviour is a separate commit."
