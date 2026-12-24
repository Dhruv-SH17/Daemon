Two bits give the predictor some patience. A loop branch is taken many times, then not taken once when the loop ends. A one-bit predictor is wrong twice for each run of the loop: at the exit, and again at the start of the next run. The two-bit counter only drops from 3 to 2 at the exit, so it still predicts taken, and it's wrong once.

It can't learn patterns. A branch that alternates is wrong half the time or worse. Real predictors add the history of recent branches, which is the next drill.

Sharing entries between branches is called **aliasing**. It's cheap, and harmless when both branches usually go the same way.
