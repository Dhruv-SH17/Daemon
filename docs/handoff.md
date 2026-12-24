# Handoff: finishing the `learning` branch

Stopped 24 December 2026 at a usage limit. Delete this file when everything below is done.

**State:** all 79 lessons, 462 checks, 220 drills and 58 problems (18 new, order 41 and up) are written, linked and load without errors. No full validation has been run on them together. The site code (lessons, drills, mock interviews) was tested, except the option shuffle added last.

## How to resume cheaply

- Start a new chat. Read this file only, not the lessons, the site code or old agent transcripts.
- Get failures from a file, never the full output: `node scripts/validate.js > validation.txt`, then `grep -A3 '^FAIL' validation.txt`. A track id checks one track: `node scripts/validate.js cpp`. It doesn't check new problems, so pass their slugs too.
- `validate.js` limits its own load across processes. Speed tests need a quiet computer, so rerun a speed failure alone before changing anything.
- Fix a handful of failures directly. Use agents only when several tracks need real work, 3 or 4 at a time, and start new ones instead of resuming old ones.

### Lead: starting an agent

Send only this, with the track id filled in. Don't paste file contents or repeat the rules.

> Finish the `<track>` track. Read "Rules for agents" and your track's row in docs/handoff.md, then do what the row says.

When it reports, don't reread its work. Run `node scripts/validate.js <track> | grep -A3 '^FAIL'`, commit that track if nothing is printed, and update its row below to "Done". Then a new session can carry on from here at any point.

### Rules for agents

1. Your job is your row's "Still to do", nothing more. Don't add lessons, drills or problems.
2. Start with `node scripts/validate.js <track> > <your temp folder>/v.txt`, then `grep -A3 '^FAIL'` on that file. Never print the full output.
3. Open only the files that a failure or your row points to. Read a section of `docs/authoring.md` only if you need a format rule. Skip the README, the site code, other tracks and git history.
4. After a fix, validate that one drill or lesson by its slug. Run the whole track once more at the end.
5. If a wrong solution passes, strengthen the test. Don't delete the wrong solution or weaken a check to get a pass.
6. For numeric answers, write one script that recomputes them all independently and prints only mismatches.
7. When proofreading, read each lesson once and fix errors of fact, broken code and unclear steps. Don't rewrite for style.
8. Edit only your track's folders in `learn/` and `drills/`. Don't run git commands that change anything, and don't start other agents. Put scratch files in your own temp folder.
9. If you're told to stop, finish the file you have open and report.
10. Report in under 80 words: what you fixed, what still fails, and what you couldn't verify. No file contents or logs.

## Where each track stopped

None of the authors sent a final report. "Final checks" means the author was told to validate and finish, but was stopped first.

| Track id | Stopped during | Still to do |
|---|---|---|
| `cpp` | Lessons, written last and in a hurry | Validate, proofread all 10 lessons |
| `algorithms` | Lessons, written last and in a hurry | Validate, proofread all 9 lessons |
| `system-design` | The last two lessons, `distributed-systems` and `databases-and-storage` | Validate, proofread all 5, those two first |
| `tools` | Finished before `system-design` | Validate, run the Python snippets in the checks |
| `probability` | Final checks | Validate, **recompute every numeric answer by script** (not known to be done) |
| `markets`, `data-structures` | Final checks | Validate, recompute the numeric answers in `markets` |
| `hardware` | Final checks | Validate |
| `concurrency` | Final checks | Validate, run thread drills several times to find flaky tests |
| `os` | Final checks | Validate, spot-check kernel version claims |
| `networking` | Final validation run | Validate |

## Then

1. Validate the 18 new problems.
2. Check in a browser that answer options are shuffled in lesson checks and mock interviews, and that marking still matches.
3. Update the README: it still says 40 problems and doesn't mention lessons, drills or mock interviews.
4. Ask before merging into `master`. Optional extra: a Python judge.
