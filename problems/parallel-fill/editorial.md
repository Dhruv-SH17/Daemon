## Approach

Turn the question round. Instead of "what is the earliest time?", ask "can it be done by time t?". By then, venue i can fill `(t - latency) / per_lot` lots, or none if `t` is before it starts. Add these up and compare with the order.

If time t is enough, every later time is too. So the answers run false, false, ..., true, true, and a binary search finds the first true.

For the upper bound, take the best single venue doing everything. For the lower bound, 1.

At the best time, the venues together may have more capacity than you need. Hand out lots until they run out, so the total is exact.

## Details that catch people out

- **Overflow in the total.** With a looser upper bound, such as the worst single venue, the search tries times near 10^18, when 100,000 venues with `per_lot` 1 could fill about 10^23 lots. The best single venue keeps the total within 10^17, but it's safer not to rely on that. Count down from the order and stop at zero, instead of adding everything up.
- **Venues that haven't started.** `t - latency` is negative for them, and a negative count would cancel out real capacity elsewhere.
- **The bounds.** `latency + per_lot * lots` is at most about 10^18, which fits. Check this aloud. With larger limits, you'd use `__int128` or a tighter bound.

## Complexity

O(venues x log(range)). The range is up to 10^18, so about 60 passes over the venues.

Giving each lot to the venue that would finish it soonest, using a heap, is also correct. It's O(lots x log venues), which is hopeless for 10^12 lots but good for small orders. The tests use it as the reference.

## Follow-up questions

- How do you know when to search on the answer? When the question asks for a smallest maximum, a largest minimum or an earliest time, when checking one candidate is easy, and when the check is monotonic.
- What if each venue has a limit on size? Cap its capacity at the limit. The check stays monotonic. If the limits add up to less than the order, there's no answer.
- What if the fill rates are uncertain? Then you'd plan with estimates, send part of the order, and plan again as fills come back.
