Work with positions, not returns. Broadcasting `starts[:, :, None] + np.arange(block)` gives every day of every block, `% n` wraps them, and a reshape puts each resample on one row. The rest is a Sharpe ratio along `axis=1` and two quantiles.

It takes O(resamples × n) time and memory. For 1,000 resamples of 2,520 days, that's 20 MB for the positions and 20 MB for the values. For more, loop over batches of rows.

**Follow-ups**

- **Why blocks?** Resampling single days throws away the link between a day and the next. If returns are positively autocorrelated, the interval comes out too narrow.
- **How long should a block be?** Longer than the dependence lasts, but short enough to have many of them. Try a few lengths, and see whether the interval settles down.
- **Why wrap round?** Otherwise the first and last few days would appear in fewer blocks than the rest.
- **What can't it fix?** It only reuses days that you've seen. If the sample has no crash in it, neither does any resample.

**Say it aloud:** "I resample the days, not the statistic, and in blocks, so that each resample has the same short-term dependence as the data."
