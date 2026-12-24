Let `d[i][j]` be the distance between the first `i` characters of `a` and the first `j` of `b`.

- If the last characters match, `d[i][j] = d[i-1][j-1]`.
- Otherwise it's 1 plus the smallest of `d[i-1][j-1]` (replace), `d[i-1][j]` (delete) and `d[i][j-1]` (insert).

The first row and column are 0, 1, 2 and so on, because turning an empty string into one of length j takes j inserts.

Each cell needs only the row above and the cell to its left, so one row is enough. The catch is the diagonal: writing `row[j]` destroys the value that the next cell needs, so save it first.

**Complexity:** O(a x b) time and O(b) memory. Under pressure, write the full table first and offer the single row as an improvement.
