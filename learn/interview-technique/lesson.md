Two people can write the same code and get different results, because the interviewer can only judge what they see and hear. This is a skill, and it improves quickly with practice.

## The shape of a coding round

| Minutes of 45 | What to do |
|---|---|
| 0 to 5 | Repeat the problem, ask questions, agree on an example |
| 5 to 10 | Explain a simple approach and its cost, then a better one. Agree before coding |
| 10 to 30 | Write it, saying what each part is for |
| 30 to 38 | Test it by hand, and fix what you find |
| 38 to 45 | Complexity, trade-offs, follow-up questions |

## Clarify

Ask questions whose answers would change your code. How large is the input? Can it be empty, repeated, negative or unsorted? What if there's no answer? Is it called from one thread or many? Three or four are enough. Then state your assumptions: "I'll assume that prices are positive integers in ticks."

## Think aloud

Say **decisions and reasons**, not every keystroke:

- "I need the smallest item many times, so a heap."
- "I'm not sure about this boundary. I'll check it when I test."

If you need quiet, say so: "Give me thirty seconds to work through this case." Silence with no explanation is the problem.

## Test your own code

Do this **before** you say you're done:

1. **Read it line by line** as if someone else wrote it.
2. **Trace the example.** Trace what the code says, not what you meant.
3. **Try the smallest inputs:** empty, one item, two items.
4. **Try the edges:** a value exactly on the limit, all items equal, the largest number.
5. **Ask what's left over after each loop.** The last group or window is the one people forget.

Finding your own bug counts in your favour. Say what's wrong before you change anything.

## When you're stuck

1. **Solve a small case by hand** and watch what you do.
2. **Say the brute force**, and look for work that it repeats.
3. **Ask which structure makes the slow step fast.**
4. **Try the usual tools:** sort, hash, two pointers, binary search, a stack, dynamic programming.
5. **Ask.** "I'm choosing between a heap and a sorted map. Am I missing something about the input?"

Needing a hint isn't a failure, but ignoring one is. If time is running out, finish the simple solution. Working and slow beats clever and unfinished.

## Collaborative rounds

Some interviews are a joint project that grows in stages, and value **clear, correct code and good communication** over speed or tricks. Choose clear names and small functions, because the next stage builds on them. Take suggestions seriously. When the requirements change, say what you'd restructure before you patch. It's fine not to finish.

Low-level rounds can want the opposite: cache lines and memory orders. If you're unsure, ask: "Should I aim for clarity first, or the fastest version?"

## Behavioural questions

Prepare five or six true stories: a hard bug, a disagreement, a failure, something you're proud of, something you learned quickly. Tell each in about two minutes: the **situation**, what **you** did and why, the **result**, and **what you'd do differently**. For a failure, pick a real one. Also prepare "why trading?", and two questions of your own.

## An eight-week plan

This assumes 8 to 10 hours a week. If you have less, stretch it out, but keep the timed practice.

| Week | Study | Practise |
|---|---|---|
| 1 | C++: lifetime, moves, smart pointers | Their drills, then problems 1, 2, 4 and 7 |
| 2 | Rest of C++, first algorithm lessons | Problems 9 to 13 |
| 3 | CPU and memory | Problems 3, 23 and 24 |
| 4 | Concurrency | Problems 14 to 16, then 33 |
| 5 | Probability, more algorithms | A probability mock, and drills every day |
| 6 | Data structures, markets | Problems 20 to 22, 29 and 30 |
| 7 | Operating systems, networking, tools | Problem 37, and the Linux and networking questions |
| 8 | System design, and this lesson | A full mock every other day |

Every week:

- **Repeat** two older drills from an empty file, against the clock.
- **Clear your mistakes** in the [questions you got wrong](/wrong).
- **Take a [mock interview](/mock)**, talking aloud throughout. Practise with another person at least twice.

If you make no progress for 25 minutes, take one hint. After reading a solution, close it and write it from memory the next day. Reading alone feels like learning, and mostly isn't.

## Common mistakes

- **Typing in minute two**, before you've agreed on the approach.
- **Hiding uncertainty.** "I don't know, but here's how I'd find out" is a good answer.
- **Defending a bug** instead of testing the case that the interviewer suggested.
- **Practising only in silence.**

## In an interview

Remember the order: understand, plan, agree, write, test. Say which step you're on, and the interviewer can always follow you.
