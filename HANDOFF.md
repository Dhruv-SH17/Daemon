# Where things were left

Written on 25 December 2026. Delete this file once the list under "Next" is done.

## Done

Items 1 to 4 of the to-do list in `project_plan.md`:

- **Spaced review** of checks, questions and drills.
- **Trading system project:** six stages under Project, and `npm run export-project`.
- **Debugging and code review:** six exercises in `debugging/`, with notes that are compared with `findings.json`.
- **Python and data work:** the judge runs Python (`judge/harness.py`, `npm run setup-python`), with ten problems (62 to 71), six drills and two lessons.

Also `npm run overview`, which writes a summary of the site and your progress for planning.

## Not done: one full validation

No full `npm run validate` has finished since these sections were added. It was stopped on purpose, to commit at this point. What has been checked:

| Part | Checked |
|---|---|
| Debugging exercises, Python problems, their drills and lessons | Each passed `validate.js` |
| Trading system stages | Each passed `validate.js`, but before `judge/judge.py` was changed to run Python too |
| Older C++ problems and drills | Only a few since `judge/judge.py` was changed. No failures so far |
| Unit tests | `npm test` passes |

`judge/judge.py` changed for C++ as well, so a full run is worth doing once.

## Next

1. Run `npm run validate` when the computer is free. It used to take hours, because every waiting job kept checking the lock files. That's fixed in `scripts/validate.js`, so it should be much quicker. If something fails, run it again by itself first: `npm run validate -- <slug>`.
2. Look at the Debugging page in a browser. The box for line numbers was restyled in `public/style.css` after it was last looked at.
3. Do items 5 (statistics and research) and 6 (interviews that change) of the to-do list. Another Claude session had written both in the same folder, and they weren't part of these commits. If `git status` still lists `interviews/` and `learn/linear-regression/`, they haven't been committed yet. Its parts of shared files such as `server.js` and `scripts/validate.js` need those new files, so commit them together.

## Worth knowing

- **Python speed tests are generous.** Most have a fixed limit of 6 to 15 seconds, so a fairly quick loop could pass. `clean-tick-file` is the clearest case.
- **Three findings have no test:** `headroom()` in `racy-risk-gate`, the movable `SpreadAlert` in `dangling-feed-client`, and the 256-item erase in `slow-position-keeper`.
- **The LeetCode links in the new Python content weren't checked,** because LeetCode blocks automated requests.
- **Python problems are left out of mock interviews,** which are aimed at C++.
- **Don't edit an exercise while its validation is queued.** Some of its files are read early, so it can fail for no real reason.
- **NumPy and pandas** for the judge are in `~/.local/share/daemon-python` in WSL. Delete that folder to remove them.

`docs/authoring.md` describes every content format, and the writing style.
