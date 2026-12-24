# Authoring guide

The reader is preparing for C++ systems and quant developer interviews at HFT firms and banks. Everything must be technically correct, and every claim that can be tested should have been tested.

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

Topics: `language`, `memory-management`, `templates`, `concurrency`, `memory-ordering`, `cache`, `cpu`, `data-structures`, `algorithms`, `networking`, `os`, `trading`, `numerics`.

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

Check with `node scripts/validate.js <slug>`. It must print "All good".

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

## Writing style

Plain, direct British English. Short sentences, common words, contractions are fine. No em dashes, no filler, no hype. Explain a technical term the first time it matters.

## Running C++ by hand

g++ is in WSL. From Git Bash, put a script in your scratch folder and run `tr -d '\r' < script.sh | wsl.exe -d Ubuntu -- bash -s`. The project is at `/mnt/c/Users/dhruv/Documents/Programming/Trading/InterviewPrep`.
