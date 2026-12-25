# Authoring guide

The reader is preparing for C++ systems and quant developer interviews at HFT firms and banks. Everything must be technically correct, and every claim that can be tested should have been tested.

## Lessons

`learn/tracks.json` lists the tracks, and the lessons in each, by topic. `learn/path.json` sets the Roadmap: see below. Each lesson is a folder, `learn/<slug>/`. `learn/atomics-and-ordering` is the model to follow.

| File | Contents |
|---|---|
| `meta.json` | `title`, `summary` (one sentence), `minutes` (reading time), `drills` (drill slugs, easiest first), `problems` (full problems that use the lesson), `questions` (ids from `mcq/` that the lesson prepares you for) |
| `lesson.md` | The lesson, 700 to 1,400 words. No top-level heading, because the page adds the title |
| `checks.json` | 3 to 6 quick checks (8 or more in the probability track) |

The reader can program, but hasn't met the topic. They need to understand it, implement it under pressure and explain it aloud.

- Open with why the topic matters, in two or three sentences. Then build up from the simplest case, one idea at a time, with small examples.
- Define each term when it first appears. Say what assumed knowledge comes from an earlier lesson, and link to it as `[title](/learn/slug)`. Link to problems as `/problems/slug`.
- Give real numbers where they help, such as cycles and nanoseconds. Say they're approximate, and which hardware they're for.
- Include a "Common mistakes" section, and end with "In an interview": what gets asked, how to answer, and a sentence or two worth being able to say.
- Diagrams are plain text inside a code block. Maths is plain text too: there's no LaTeX.
- Compile and run every complete program, and check any claim about output, size or speed that you can.

A check is either multiple choice (2 to 4 options, one correct, each with `why`) or a number:

```json
{ "id": "counting-1", "question": "Markdown", "answer": 0.375, "tolerance": 0.001, "unit": "optional", "explanation": "Markdown" }
```

Ids start with the lesson's slug. Readers can type `3/8`, `0.375` or `37.5%`. Without a `tolerance`, whole numbers must be exact, and others must be within 0.5%. Checks should make the reader think, not repeat a sentence from the lesson.

### The Roadmap

`learn/path.json` has every lesson once, in the order to study them. `npm test` checks it.

- `stages` lists the lessons. `first` has the drills and problems to do if time is short. Each must belong to a lesson in that stage or an earlier one.
- `interviews` puts every mock interview `after` a lesson. For an interview that changes, more than half of the lessons it uses must come first. A few surprises are fine.
- `needs` lists what each lesson depends on. A lesson can't come before one it needs.

When you add a lesson or an interview, add it here too. A lesson that's missing still shows at the end of the Roadmap, but the test fails.

`priority` in the same file is for the interview plan on the dashboard. It groups the lessons most likely to come up, with the most important first in each group, and has the problems and interviews to do with each group. A lesson brings along the ones it needs, so those don't have to be listed. `larger` has the lessons to cover before each debugging exercise and project stage. Add a new one there, or it won't be in any plan.

## Drills

A drill is a small coding exercise in `drills/<slug>/`. It has the same files as a problem (below), with these differences:

- `description.md` starts at "Task" and has no prerequisites. The lesson covers them. Keep it short: task, interface, requirements, example.
- `meta.json` needs no `order` or `related`. `estimatedMinutes` is the time to aim for in an interview, usually 5 to 20.
- At least one wrong solution, showing the mistake that the lesson warns about.
- `editorial.md` is short. End it with a "Say it aloud" line where that helps.

Order a lesson's drills so that they build up: first use the idea alone, then find or fix a bug in given code, then write the real thing from an almost empty file, as in an interview. Topics that can't be judged as code, such as kernel bypass, can have simulations of the logic, or no drills and more checks.

## Coding problems

Each problem is a folder, `problems/<slug>/`. `problems/spsc-queue` is the model to follow.

| File | Contents |
|---|---|
| `meta.json` | `title`, `difficulty` (`easy`, `medium`, `hard`), `order`, `topics` (see below), `summary` (one sentence), `estimatedMinutes`, `hints` (2 to 4, from gentle to specific), `related` (2 to 4 of `{title, url}`), and optionally `forbidden` (`{pattern, message}`), `flags` (extra compiler flags) and `timeoutSec` |
| `description.md` | "Prerequisites" (what to know already, and what to study first, with links), then "Task", interface, requirements, constraints, an example, and "Why this matters" |
| `starter.hpp` | The interface with TODO bodies. It must compile with the tests, but fail them |
| `solution.hpp` | The reference solution, written as a strong candidate would |
| `editorial.md` | Approach, trade-offs, complexity, and follow-up questions with short answers |
| `tests.cpp` | Includes `solution.hpp` first, then `harness.hpp` |
| `wrong/*.hpp` | At least 2 plausible wrong solutions that the tests must catch |

Topics: `language`, `memory-management`, `templates`, `concurrency`, `memory-ordering`, `cache`, `cpu`, `data-structures`, `algorithms`, `networking`, `os`, `trading`, `numerics`, `python`, `data`, `sql`, `testing`.

### The judge

- g++ 15, `-std=c++20`, Linux x86-64 (Zen 5, AVX2). One process per test.
- `SAMPLE` runs on Run and Submit, and should match the description's examples (2 to 4 of them). `TEST` runs on Submit. Both use ASan, UBSan and leak detection, with a 5 second limit.
- `THREAD_TEST` runs under ThreadSanitizer, with a 15 second limit. Keep it under 2 seconds. Use it for anything with threads. TSan does not support `atomic_thread_fence`, so problems must be solvable without fences.
- `PERF_TEST` runs at `-O2` without sanitizers, with a 15 second limit. Compare against a simple baseline written in the test, not absolute time, and leave a wide margin: the reference must pass with at least a 2x margin on a busy laptop. Call `jh::metric(name, value, unit)` to show the figure. Only use it where speed is the point.
- `THREAD_TEST` and `PERF_TEST` are skipped if any functional test fails.
- Checks: `CHECK`, `CHECK_MSG(cond, msg)`, `CHECK_EQ(actual, expected)`, `CHECK_NEAR`, `CHECK_THROWS_AS`. They work from any thread. Wrap an argument containing template commas in parentheses.
- `#define JH_COUNT_ALLOCS` before including the harness gives `jh::alloc_count()` and `jh::free_count()`.
- Also available: `jh::do_not_optimize`, `jh::clobber`, `jh::best_ns(reps, fn)`.
- `forbidden` patterns run on the code with comments and string literals blanked. Use them only to stop an answer that sidesteps the exercise, and state each one in the description. Don't match so broadly that valid answers are rejected.

### Rules

- The tests may only check behaviour the description states. If a valid solution could differ (names, tie-breaking, return on error, thread-safety), the description must settle it.
- Test edge cases: empty, full, one element, self-assignment, wraparound, move-only types, throwing constructors, leaks. For algorithms, include a randomised test against a simple reference with a fixed seed.
- Make failure messages useful. Prefer `CHECK_EQ` to `CHECK`.
- The solution must include every standard header it uses, and compile without warnings.
- Don't put the answer in the description or starter. That's what the hints and editorial are for.
- Every link must be to a page you are confident exists. LeetCode problem numbers and slugs must match. Prefer LeetCode for practice, and cppreference for background. If you can't find 2 real ones, use fewer.
- Don't claim that a particular firm asks a question.

Check with `node scripts/validate.js <slug>`. It takes problems, drills, debugging exercises, project stages, lessons (with their drills) and track ids, and must print "All good".

## Python problems and drills

A problem or drill is in Python if it has a `tests.py`. The files are the same, but end in `.py`: `starter.py`, `solution.py`, `tests.py` and `wrong/*.py`. The starter's functions raise `NotImplementedError`, and have type hints and a docstring. Give Python problems the topic `python`, and `data` if they're about cleaning or joining data.

- Python 3.14, NumPy 2.5 and pandas 3.1, from `npm run setup-python`. Nothing else is installed. Each test is its own process, and imports take about 0.4 seconds.
- pandas 3 always copies on write, stores text as the `str` dtype, and doesn't default to nanosecond timestamps. State the dtypes and time units that go in and come out.
- `tests.py` imports what it needs from `harness` and `solution`:

```python
import pandas as pd
from harness import check_frame, metric, best_ms, perf, sample, test
from solution import clean


@sample("the example")
def _():
    check_frame(clean(pd.DataFrame({"price": [1.0]})), pd.DataFrame({"price": [1.0]}))
```

- `@sample`, `@test` and `@perf` mean the same as `SAMPLE`, `TEST` and `PERF_TEST`. The limits are 10, 10 and 30 seconds.
- Checks: `check(condition, message)`, `check_eq` (plain values), `check_close` (two numbers), `check_array`, `check_frame` (DataFrame or Series, with the index, dtypes and column order), `check_raises(kind, fn, *args)`. Also `metric(name, value, unit)` and `best_ms(fn, repeats=3)`.
- Say whether the input may be changed, and test it. Test empty input, missing values, duplicate timestamps and unsorted rows, wherever the description allows them.
- Where vectorising is the point, compare with a plain loop in a `@perf` test, with a wide margin. Don't ban loops with `forbidden`.

## SQL problems and drills

A problem or drill is in SQL if it has a `starter.sql`. The other files are `solution.sql`, `tests.py` and `wrong/*.sql`. Give it the topic `sql`. `problems/sql-trades-and-quotes` is the model to follow.

- Answers run on the SQLite that comes with Python in WSL (3.46). NumPy and pandas aren't needed.
- Each test makes its own database with `sqlite3.connect(":memory:")`, fills it, and passes it to one of these, from `harness`:

| Function | What it does |
|---|---|
| `run_query(db, params)` | Runs the answer, which must be one query that changes nothing. Returns the column names and rows |
| `query_plan(db, params)` | The steps that SQLite would take, for checking that an index is used |
| `run_script(db, may_fail=False)` | Runs an answer with several statements, such as inserts and transactions. With `may_fail`, returns the error |
| `check_rows(actual, columns, rows, ordered=True)` | Compares what `run_query` returned with the right columns and rows |

- Give the tables, with their types, keys and which columns can be `NULL`. Give the names and order of the columns to return, and the order of the rows, including ties.
- Compare with a plain Python version on small random tables that have ties, gaps and `NULL`s.
- Say so where another database, such as PostgreSQL, behaves differently.

## Exercises where the reader writes the tests

`problems/test-the-position-keeper` is the model to follow. The reader writes a function that checks an implementation, and `tests.cpp` runs it on several.

- Include at least two correct versions, built differently, so that checks can't rely on how one of them works. Each broken version has one believable mistake.
- The description must settle everything that a check could test. If it's silent on something, a fair check could reject a correct version.
- When a broken version gets through, give a hint about what to think about, not the answer.
- `wrong/` has weak sets of checks, and at least one that rejects a correct version.

## Debugging exercises

Each is a folder, `debugging/<slug>/`, in the same format as a problem, in C++ or Python. The reader reviews the code first, and notes problems on its lines. Then they compare their notes with the findings, fix the code and submit it.

- `starter` is the code to debug: 300 to 500 lines, complete, compiling without warnings, and believable as a colleague's work. Its comments must not hint at the problems, but a comment may be wrong, as in real life.
- `solution` is the same code with the smallest good fix, not a rewrite.
- `findings.json` lists what's wrong in the starter. `kind` is `bug`, `race`, `slow` or `design`. `lines` are ranges in the starter, as narrow as possible, since a note counts if it's within one line of them:

```json
[{ "title": "The lock is dropped before the update", "kind": "race", "lines": [[120, 124]], "why": "Markdown: what goes wrong, when, and how to fix it" }]
```

- Put the most serious finding first. Include 1 to 3 main problems that the tests catch, and some smaller ones that a good reviewer would raise. Don't list matters of taste. Everything else in the code must be right.
- `description.md` says what the code is for, what's been observed ("the gateway stalls for 40 ms at the open"), and what the fixed code must do. It has the interface that the tests rely on, but doesn't say where the problem is.
- `wrong/` has partial fixes, such as one that treats the symptom.
- `editorial.md` explains how to find the problem: what to read first, what tool shows it, and with what output. Then the fix, how to prevent it, and follow-up questions.
- `meta.json` needs `order`, and `related` is optional.

## Project stages

The trading system in `project/` is built in stages, `project/<slug>/`, in the same format as a problem, with these differences:

- `meta.json` needs `order` and `file` (the name that later stages include it by, such as `feed_handler.hpp`), and `related` is optional.
- `types.hpp`, `exchange.hpp` and every earlier stage's file are beside `tests.cpp`. When validating, earlier stages are the reference solutions. On the site, they're the user's own accepted code.
- So the description must settle every behaviour that a later stage relies on, and the tests must check it. Otherwise a user's accepted code could fail a later stage.

## Interviews that change

Each is a folder in `interviews/`, with a `meta.json` and one numbered folder for each part: `1/`, `2/` and so on.

The interview's `meta.json` has `title`, `order`, `topics` and `summary`. Each part has:

| File | Contents |
|---|---|
| `meta.json` | `title`, `minutes` to aim for, `ask` (the question to answer in words), `points` (what a good answer covers), `hints` and `lessons` |
| `prompt.md` | What the interviewer asks for now, with every rule that the tests check |
| `starter.hpp` | In part 1 only |
| `tests.cpp` | Tests for this part, and for what earlier parts asked for if it still holds |
| `solution.hpp` | The reference solution, which is also the starting code of the next part for anyone who didn't solve this one |
| `editorial.md` | How to solve it, and what the interviewer wants to hear |
| `wrong/` | At least one wrong solution, each with a mistake that people really make |

- **Make each part a real change.** The solution of the part before must fail or not compile against the new tests, and the validator checks this.
- **Keep the interface close to the one before**, so that the user's own code is worth carrying on from.
- **Test speed against a baseline** measured in the same test, such as a scan, and leave a wide margin.

`npm run validate -- price-alerts` checks one interview, and `npm run validate -- price-alerts/2` one part.

## Multiple choice questions

Each file in `mcq/` is a JSON array of:

```json
{
  "id": "cache-01",
  "topic": "cache",
  "difficulty": "medium",
  "question": "Markdown, including any code block",
  "options": [
    { "text": "Markdown", "correct": true, "why": "Why this is right" },
    { "text": "Markdown", "why": "Why this is wrong" }
  ],
  "explanation": "Markdown: the full explanation, shown after answering"
}
```

- Exactly 4 options, one correct. The site shuffles them, so never refer to an option by letter or position, and don't use "all of the above".
- `why` speaks to the misconception behind that particular choice, in one or two sentences.
- The correct option must not stand out by being the longest or most hedged.
- There must be one defensible answer. State the assumptions it depends on: the C++ standard, x86-64 or ARM, compiler, 64-byte cache lines.
- Prefer reasoning over trivia: "what does this print", "which line is undefined behaviour", "why is this slow".
- Compile and run every snippet whose output or validity the question depends on. Use the sanitizers for undefined behaviour.

Check with `node scripts/validate.js <file>.json`.

## Behavioural questions

`behavioural/questions.json` has the `themes` that stories are sorted by, and the `questions`, each with the themes that suit it. Follow the ones that are there.

## Writing style

Plain, direct British English. Short sentences, common words, contractions are fine. No em dashes, no filler, no hype. Explain a technical term the first time it matters.

## Running C++ by hand

g++ is in WSL. From Git Bash, put a script in your scratch folder and run `tr -d '\r' < script.sh | wsl.exe -d Ubuntu -- bash -s`. The project is at `/mnt/c/Users/dhruv/Documents/Programming/Trading/InterviewPrep`.
