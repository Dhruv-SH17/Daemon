Without a transaction, each statement commits by itself. A crash between the two leaves the fills in both places, and the next run counts them twice. With `BEGIN` and `COMMIT`, either both changes last or neither does.

- **Upsert.** `INSERT ... ON CONFLICT DO UPDATE` inserts or updates in one statement. Checking first and then choosing leaves a gap in which another connection can insert the same symbol.
- **`excluded`** is the row that couldn't be inserted. `SET qty = excluded.qty` would replace the position instead of adding to it.
- **`BEGIN IMMEDIATE`** takes SQLite's write lock at the start, so no other connection can add a fill between the two statements. In PostgreSQL at its default level, one could, and the `DELETE` would remove it uncounted. There, use `DELETE ... RETURNING` to feed the insert.

The pattern is general: to process something **exactly once**, record the result and the fact that it's done in the same transaction.

**Say it aloud:** "What state are we in if it dies between these two lines?"
