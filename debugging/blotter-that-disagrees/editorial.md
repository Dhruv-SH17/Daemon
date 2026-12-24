## Finding it

**Write the rule down first.** "The positions are the sum of the trades that aren't busted." Every item in the report breaks it, so check it after every message:

1. Send random messages, with few ids and few books so that they collide.
2. After each one, add up the trades again and compare.
3. Print the message that first caused a difference.

This finds a failing case in a fraction of a second, and names the handler. Reading the handlers with the rule in mind then shows why:

| Handler | Out, change, in? | Busted trades? | Count kept? |
|---|---|---|---|
| `on_correct` | An early return after "out" | Forgotten | Yes |
| `on_move` | Changes first | Forgotten | Forgotten |
| `on_bust`, `on_reinstate` | Yes | Yes | Yes |

## The fix

The table is also the argument for a new design. Three steps, a condition and a count have to be right in each of four handlers, and the only help is a comment.

`Ledger` owns the trades, the positions and the counts. It has `add` and `replace`, and hands out trades only as `const`. One private function, `count`, adds a trade to the totals or takes it out, and it's the only code that looks at `busted` for that purpose.

Each handler becomes: find the trade, copy it, change the copy, check it, replace. Checks come before any change, so a rejection can't leave half of one behind.

`within_limits` takes a `Trade`, so its arguments can't be swapped.

**Why not only fix the handlers?** It would pass the tests, and it's what was done the last two times. The next handler, such as one that changes a trade's symbol, would have the same five chances to go wrong.

## How to prevent it

- When the same fact is stored twice, give both copies one owner with a small interface.
- Don't return a pointer to data that must follow a rule, unless it's `const`.
- Treat a comment that says "remember to" as a request for a better interface.
- Be careful with neighbouring parameters of the same type. Pass the object, or use small types such as `struct Qty { std::int64_t value; };`.

## Follow-up questions

- **Why keep positions at all, if they can be added up from the trades?** For speed: reading a position is a lookup, not a loop over the day. If the day had 100 trades, adding them up on request would be the better design.
- **What if `replace` throws halfway?** Copying a string or adding to a map can run out of memory. To be safe, do everything that can throw first, and then only change numbers and swap.
- **How would you add a history of changes?** Record the old and new trade in `replace`. There's one place to do it now.
- **How would you check the rule in production?** Add up the trades now and then, on a quiet thread or in the evening, and raise an alarm. Don't silently correct the positions, or you'll never find the cause.

Say it aloud: "These are different bugs with one cause: two copies of the truth, and every caller has to keep them equal. I'd fix that once, and add a test that compares them after random changes."
