Everything follows from one inequality: labels `i < j` overlap if `i + horizon > j`.

- **Before the test block**, the training row comes first. The closest test label starts at the block's first row, so keep `i + horizon <= first`.
- **After it**, the test row comes first. The last test label ends at `last + horizon`, so keep `i >= last + horizon`. The embargo moves that further out.

For walk-forward, the last training row is `first - horizon`, so the first block that has a full training set starts at `train_size + horizon - 1`.

**Why have an embargo as well?** Purging deals with labels. But the features of a row just after the test block look back over the test period, through moving averages for example, and errors are correlated from one day to the next. The embargo is a cruder margin for those. It isn't needed in walk-forward, which never trains on rows after the test.

**Which one should you use?** Walk-forward copies what you'd have done in real life, but it gives one path through history, and the early models have little data. K-fold uses every row, but trains on the future, so it answers "is there a stable relationship?" rather than "what would I have earned?"

**Say it aloud:** "With 20-day labels, I drop the 19 rows before each test block, because their labels run into it."
