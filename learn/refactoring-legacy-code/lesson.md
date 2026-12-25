Most of the job is changing code that already exists. It was written by someone who has left, it has few tests, and it makes money every day. Practical interview rounds copy this on purpose: here's some working code, now add a feature. What's judged is how you keep it working.

## What refactoring means

**Refactoring** is changing the structure of code without changing its behaviour. If behaviour changes, it's a feature or a fix. Keep the two apart. Then, when something breaks, you know which kind of change to look at.

Refactor for a reason: because the next change would be hard. "It's ugly" isn't one, if nobody has to touch it.

## Pin it down first

You can't keep behaviour the same unless something tells you when it changes. **Characterisation tests** record what the code does now, right or wrong:

1. Call the old code with some input.
2. Write down whatever it returns as the expected answer.
3. Repeat, until every branch has been reached.

Choose the inputs from the code's constants. If it compares `qty` with 500, use 499, 500 and 501. If there are few combinations, try them all.

Where the old and new versions can both be linked, compare them directly:

```cpp
for (long qty : {-1L, 0L, 1L, 499L, 500L, 501L, 9999L, 10000L})
    for (bool vip : {false, true})
        assert(new_fee(qty, vip) == old_fee(qty, vip));
```

If you find something that looks like a bug, **keep it**. Someone may depend on it, and a client's bill certainly does. Note it down, ask, and fix it later as a change of its own.

## Finding a seam

Old code is often hard to call at all, because it opens a socket halfway through. A **seam** is a place where you can change what happens without editing the code around it. Common ways to make one:

- **Pass it in.** Turn a global or a call to `now()` into a parameter with a default. Existing callers don't change.
- **Pull out the decision.** Split a function into reading, deciding and acting. The middle becomes a pure function, which is easy to test.
- **Wrap it.** Put an interface around the socket or the vendor's library.
- **Sprout.** Write the new feature as a new function, with tests, and add one call to it in the old code.

Here's the second one:

```cpp
// Before: reads, decides and sends, all mixed together
void hedge(Broker& broker);

// After: this part has all the rules, and needs no broker
std::optional<long> decide_hedge(long position, long limit);
```

You're editing before you have tests, so keep these first edits tiny and mechanical. Let the compiler check them.

## Small steps

Each step should compile, pass the tests, and be small enough to undo without regret:

- **Rename** something to say what it is.
- **Extract** a block into a function.
- **Return early** instead of nesting.
- **Replace a flag argument** with two functions.
- **Replace a chain of conditions** with a table or a map.

Run the tests after each one, and commit when they pass. If a step goes wrong and you can't see why within a few minutes, go back to the last commit and take a smaller one. That's faster than debugging.

Nested conditions usually flatten well:

```cpp
// Before
if (o.qty > 0) {
    if (!halted) {
        send(o);
    } else { reject(o, "halted"); }
} else { reject(o, "quantity"); }

// After
if (o.qty <= 0) return reject(o, "quantity");
if (halted) return reject(o, "halted");
send(o);
```

## Rewriting

"Let's rewrite it" is tempting and usually wrong. The old code holds years of fixes for cases that nobody remembers. The new one starts without them, and brings in no value until it's finished.

It's safer to replace it **piece by piece** behind the same interface, with both versions in place. For something risky, run them **side by side** in production: act on the old answer, compare it with the new one, and log each difference. Switch once the log has been quiet for long enough, and keep the old path for a while behind a setting.

## Commits that help

A commit is a message to a person who's trying to understand a line in two years, often during an incident.

- **One purpose each.** Never mix a move or a rename with a change in behaviour. The one line that matters would be lost among 400 that don't.
- **Every commit builds and passes.** That's what lets `git bisect` find the one that broke something.
- **Say why.** The diff already shows what changed.

```
Reject orders above the venue's size limit

The venue drops them without a reply, so we waited 30 s for each
one and blocked the symbol. Reject locally instead.
```

The first line is short, and reads like an instruction. Then comes the reason, and anything surprising.

## Reviewing code

When you review, look in order of cost. A wrong design is dearer than a wrong name:

1. **Should this change exist, and in this form?**
2. **Is it correct?** Try the edges: empty, full, called twice, called from two threads. What happens when it fails halfway?
3. **Would the tests fail if it were wrong?**
4. **Can the next person understand it?**
5. Leave formatting to a tool.

Say what's wrong, why it matters and what you'd suggest, about the code and not the person: "If `send` throws here, the lock is never released. Could this be a `lock_guard`?" Mark what must change and what's only a preference. Ask when you aren't sure.

When you're reviewed, keep changes small. Under about 400 lines is a common guideline, because attention fades. Read your own diff first. You'll find something.

## Common mistakes

- **Refactoring and adding a feature in one commit.**
- **Fixing oddities on the way**, without telling anyone.
- **A branch that lives for a month.** Merging it is a risk of its own.
- **Tidying everything nearby.** The review becomes impossible, and the fix waits.
- **Approving a large change** because reading it properly would take too long.

## In an interview

Given existing code, don't start typing. Read it, run it, and say what you'll do: "First I'll write a few tests that pin down what it does now. Then I'll pull this decision out into its own function, and then the feature is a small change." If you spot a bug that you weren't asked about, mention it, and ask before you fix it. For "tell me about a refactor", say what change it made possible, how you knew that nothing broke, and how you released it.
