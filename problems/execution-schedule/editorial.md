## Approach

After some slots have passed, the only thing about the past that affects the future is **how many lots are left**. How they were sold doesn't matter. That's the state.

`best[t][left]` is the lowest cost of the first t slots, ending with `left` lots unsold. To get there, slot t sold some q, from a state with `left + q`:

`best[t][left] = min over q of best[t-1][left + q] + impact * q^2 + (fee if q > 0) + risk * left`

The answer is `best[slots][0]`. Only the previous row is needed for the costs, but keep the chosen q for every state, so that you can walk back and rebuild the plan.

## Why not something simpler?

Without fees, the cost is convex: each extra lot in a slot costs more than the one before. Then a greedy method is correct. Give out one lot at a time to whichever slot has the lowest extra cost, including the risk of waiting for that slot.

The fee breaks this. The first lot in a slot is expensive and the next ones are cheap, so a choice that looks bad for one lot can be right for a hundred. When a fixed cost appears, think of dynamic programming.

## Details that catch people out

- **States that can't be reached.** Adding a cost to `INT64_MAX` overflows. Skip them.
- **Order of the costs.** Risk applies to what's left **after** the slot, not before.
- **No slots.** With nothing to sell the cost is 0. Otherwise it's impossible. The table handles both if you start with the right state.

## Complexity

O(slots x lots x max_per_slot) time, which is at most 50 million steps here. Memory is O(slots x lots) for the choices.

The minimum over q can be found faster. The impact cost is a parabola in q, so each row is a lower envelope of parabolas, which takes O(lots) with the convex hull trick, or a sliding version of it because of the limit. Name it, but don't write it unless asked.

## Follow-up questions

- What if prices move at random? With this cost model, a random walk with no drift doesn't change the expected cost, so the best schedule can be fixed in advance. If you react to prices, the price or a signal joins the state.
- What about impact that lasts? If selling now makes later sales worse, the state must include that. A decaying impact adds a second dimension.
- What if there are millions of lots? Work in blocks of lots, or use the continuous solution and round it.
