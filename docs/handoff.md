# Handoff: finishing the `learning` branch

Stopped 24 December 2026 at a usage limit. Delete this file when everything below is done.

**State:** all 79 lessons, 462 checks, 220 drills and 58 problems (18 new, order 41 and up) are written, linked and load without errors. No full validation has been run on them together. The site code (lessons, drills, mock interviews) was tested, except the option shuffle added last.

## How to resume cheaply

- Start a new chat. Read this file only, not the lessons, the site code or old agent transcripts.
- Get failures from a file, never the full output: `node scripts/validate.js > validation.txt`, then `grep -A3 '^FAIL' validation.txt`. A track id checks one track: `node scripts/validate.js cpp`. It doesn't check new problems, so pass their slugs too.
- `validate.js` limits its own load across processes. Speed tests need a quiet computer, so rerun a speed failure alone before changing anything.
- Fix failures directly. Only use agents if many tracks fail: one per track, given its row below and `docs/authoring.md`. Agents edit only their own folders and don't use git.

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
