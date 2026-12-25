A `LEFT JOIN` keeps every order. Where there are no fills, it adds one row with NULL in the columns from `fills`. The sum of that is NULL, not 0, so `coalesce` supplies the 0.

Without `coalesce` in the `HAVING`, the test is `NULL < 50`, which isn't true, and the unfilled order disappears again. This is the trap: the left join is right, and a later clause undoes it.

**Say it aloud:** "Which rows have no match, and do I want to keep them?"
