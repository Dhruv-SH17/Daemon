An index is sorted by the column's value. Once the column is inside a function, the database can't tell which part of the index matches, so it checks every row. Move the work to the other side: compare the **bare column** with a range.

`BETWEEN '2026-01-01' AND '2026-01-31'` is the usual mistake. `'2026-01-31 09:30:00'` sorts after `'2026-01-31'`, so it loses the whole of the last day. A range that includes its start and excludes its end has no such edge, and works for any precision.

The same happens with `price * 1.1 > 100`, `lower(name) = 'acme'`, and a text column compared with a number. If you can't rewrite the condition, you can index the expression itself.

**Say it aloud:** "Keep the indexed column on its own on one side of the comparison."
