# Where things were left

Written on 25 December 2026. Delete this file once the list under "Next" is done.

## Done

- **Spaced review**, the **trading system project**, **debugging exercises**, **Python and data work**, **statistics**, and **interviews that change as you go**.
- **SQL and databases:** five lessons, 11 drills and six problems, run on SQLite.
- **Modern C++:** ranges, `std::expected` and coroutines.
- **Testing and code design:** four lessons, 11 drills and four problems, some of which have you write the tests.
- **Behavioural interviews:** a lesson, and a page for writing and practising stories.
- **Maths for quants:** three lessons, five drills and a problem.

A full `npm run validate` passed on 25 December 2026, with every exercise, lesson and question. All 103 lessons were also read through for mistakes, and the ones found were fixed. Doubtful claims were run or looked up. Most timings in the lessons weren't measured again.

## Next

1. **An interview path:** one order through all the lessons, with the likeliest topics and what they depend on first, for a trading firm.
2. **A third profiling exercise:** find the cause of slow code from its profile and counters, then fix it.

## Worth knowing

- **Python speed tests are generous.** Most have a fixed limit of 6 to 15 seconds, so a fairly quick loop could pass. `clean-tick-file` is the clearest case.
- **Three findings have no test:** `headroom()` in `racy-risk-gate`, the movable `SpreadAlert` in `dangling-feed-client`, and the 256-item erase in `slow-position-keeper`.
- **The LeetCode links in the new Python content weren't checked,** because LeetCode blocks automated requests.
- **Python problems are left out of mock interviews,** which are aimed at C++.
- **Don't edit an exercise while its validation is queued.** Some of its files are read early, so it can fail for no real reason.
- **NumPy and pandas** for the judge are in `~/.local/share/daemon-python` in WSL. Delete that folder to remove them.

`docs/authoring.md` describes every content format, and the writing style.
