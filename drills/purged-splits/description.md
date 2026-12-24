## Task

Row `i` of a table has features known at close `i`, and a **label**: the return from close `i` to close `i + horizon`. Neighbouring labels share days, so an ordinary split lets the training rows see part of the test's answers. Write two splits that don't.

```python
Split = tuple[np.ndarray, np.ndarray]    # row numbers for training, and for testing

def walk_forward(n: int, train_size: int, test_size: int, horizon: int) -> list[Split]:
def purged_kfold(n: int, folds: int, horizon: int, embargo: int) -> list[Split]:
```

Labels `i < j` **overlap** if `i + horizon > j`. If `i + horizon == j`, one ends at the close where the other starts, which is fine.

## Requirements

Rows are numbered from 0 to `n - 1`, and all have a label. Every array holds integers in increasing order.

`walk_forward` only ever trains on the past:

- Test blocks have exactly `test_size` rows. Each starts at the row after the last one ended.
- Each training set is the latest `train_size` consecutive rows that come before the test block, and whose labels don't overlap any label in it.
- The first test block starts at the earliest row that allows a full training set.
- Stop when there aren't enough rows left for a full test block. The list may be empty.

`purged_kfold` tests on every row once:

- Cut the rows into `folds` consecutive blocks. If they can't be equal, the first `n % folds` blocks have one more row than the rest.
- For each block in turn, train on every row outside it, before and after, whose label doesn't overlap any label in the block.
- **Embargo**: of the rows after the block that are left, also drop the first `embargo`. A training set may be empty.

`train_size`, `test_size` and `horizon` are at least 1, `embargo` is at least 0, and `2 <= folds <= n`.

## Example

```python
walk_forward(10, train_size=4, test_size=2, horizon=2)
# train [0 1 2 3], test [5 6]
# train [2 3 4 5], test [7 8]

purged_kfold(10, folds=2, horizon=2, embargo=1)
# train [7 8 9],   test [0 1 2 3 4]
# train [0 1 2 3], test [5 6 7 8 9]
```

In the first split, row 4 can't be used for training. Its label runs to close 6, and the first test label starts at close 5.
