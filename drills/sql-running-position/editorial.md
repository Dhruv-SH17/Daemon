With an `ORDER BY`, a window's default frame is `RANGE BETWEEN UNBOUNDED PRECEDING AND CURRENT ROW`. `RANGE` treats rows with equal values as one step, so with `ORDER BY filled_at` alone, both fills at second 60 show 70. The answer is right at the end of each second and wrong inside it, which is easy to miss.

Adding `fill_id` makes the order unique, so there are no ties. Writing `ROWS UNBOUNDED PRECEDING` would also count one row at a time, but the order of tied rows would then be up to the database.

The `ORDER BY` at the end only sorts the output. It has nothing to do with the one in the window.

**Say it aloud:** "Partition by what gets its own total, and order by something unique."
