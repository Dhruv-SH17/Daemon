Your first try used to be half of `max_load`. That was sensible while `max_load` meant something. Now it's noise, so a method that starts from it is led by noise.

What do you have instead? Only the bottom of the range. So work upwards, and ask how fast.

- **Fixed steps**, such as 100 at a time, are fine for an answer of 50 and hopeless for a thousand million.
- **Doubling** (1, 2, 4, 8...) reaches an answer of n in about log2(n) tries, and never goes past twice the answer.

Once it breaks, you have a range again: above the last load that was fine, up to the first that broke. Search it as before. That range is about as wide as its lower end, so it takes about log2(n) more.

**Cost.** About 2 log2(n) tries, whatever `max_load` is. An answer of 50 takes 12. For the largest answers, it's twice what plain halving needs. That's the price of not knowing the size.

**The end of the range.** Doubling rarely lands on `max_load`. If the next step would pass it, try `max_load` itself. If you stop at the last power of two, you miss everything above it.

**Say it aloud:** "I don't trust the upper limit, so I'll find my own by doubling, then search the last gap."

**Follow-up: can you do better than 2 log2(n)?** Yes. The doubling part is itself a search for a number, the exponent, in a row of "fine" and then "breaks". Double the exponent too, then halve on it, which finds the size in about 2 log2(log2(n)) tries. The total is then close to log2(n), but the code is longer, and the gain is small unless tries are very costly.
