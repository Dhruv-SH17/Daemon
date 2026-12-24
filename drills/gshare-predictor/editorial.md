With history in the index, the same branch uses a different counter in each situation. For an alternating branch, "just taken" and "just not taken" lead to different counters, and each one is always right once it has warmed up.

The bug to avoid is updating the history first. `update` would then train a counter that `predict` never looked at.

Gshare is from 1993. Modern predictors follow the same idea with several tables and history lengths (the TAGE family), and can learn patterns that repeat over hundreds of branches. What they can't learn is a branch that depends on random data. If the outcome is a coin toss, no history helps, and the cure is to remove the branch.
