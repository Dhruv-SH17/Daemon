Good engineers fail this round because they treat it as a chat and make things up as they go. It has right and wrong ways to answer, like any other round. Five or six prepared stories cover nearly every question, and a few evenings are enough to get them ready.

Write yours down and rehearse them on the [stories page](/mock/stories).

## What they're looking for

The interviewer is trying to predict how you'll behave, using what you've done as evidence. In a trading firm, they mostly want to know:

- **Do you own your mistakes?** Mistakes cost money within seconds, so people must speak up at once.
- **Can you disagree and still get along?** Desks are small, and people are direct.
- **Do you know what you don't know?** Confident and wrong is the expensive combination.
- **Do you finish things?** And do you know why they mattered?

They're also checking that the work on your CV was yours. Expect "What did *you* do?" and "Why not do it another way?".

## The shape of a story

| Part | Share | What to say |
|---|---|---|
| **Situation** | 15% | Where you were, what was wrong, and why it mattered |
| **What you did** | 60% | Your decisions, in order, each with its reason |
| **Result** | 15% | What changed, with a number if there is one |
| **What you'd do differently** | 10% | What you learned, and where you've used it since |

This is often called STAR: situation, task, action, result. Most people spend too long on the situation. If you're a minute in and haven't yet said "so I...", you've lost them.

Aim for about **two minutes**, or 250 to 300 words. Then stop. They'll ask about the part that interests them, and those follow-ups are where you do well.

## An example

Take the question "Tell me about a hard bug". Here's a weak answer:

> We had a problem where our service was sometimes slow, and it was really hard to find. We tried lots of things, and in the end it was the logging, so we fixed it and everyone was happy.

And a better one:

> In my last internship, our price service would freeze for about 200 milliseconds, a few times a day. Nobody could reproduce it, and clients had started to complain.
>
> I didn't want to guess, so first I recorded the time of every request, and found that the freezes always came on the hour. That ruled out load. I listed everything that ran hourly, and found that the log file was rotated then. One thread compressed the old file while holding the lock that every request needed in order to log.
>
> I moved the compression outside the lock. I also added an alert on the slowest request in each minute, because we'd only heard about this from clients.
>
> The freezes stopped, and the slowest request went from 200 milliseconds to 4. If I did it again, I'd add the measurements on the first day. I lost two days reading code before I had any evidence.

It's better because each step has a reason, "I" and "we" are used honestly, there are numbers, and the lesson is specific.

## Choosing your stories

Pick stories that can each answer several questions:

1. A hard technical problem
2. A failure or mistake that was yours
3. A disagreement
4. Something you did without being asked
5. Working under pressure, or with too much to do
6. Learning quickly, or taking criticism

They don't have to come from a job. University projects, open source, a society or a part-time job all count. A small story told in detail beats a big one told vaguely.

**They must be true.** Follow-up questions go three or four levels down, and an invented story runs out of detail at the second. If you can't share something confidential, say so and describe it in general terms. Interviewers notice when someone gives away a former employer's secrets.

## The failure question

Many people answer this one badly. A good answer has a real failure with a real cost, your own part in it, how you put it right, and what has changed since. "I care too much" isn't a failure. Neither is "my teammate didn't deliver".

Choose something you've recovered from. Avoid anything that raises a doubt about honesty.

## Questions about you

- **Tell me about yourself.** 60 to 90 seconds: what you do now, one or two things that matter for this job, and why this is the next step.
- **Why trading?** Give something you've done as evidence, not an adjective. "I built an order book to learn about caches, and couldn't stop trying to make it faster" beats "I like fast-paced environments".
- **Why us?** Test your answer by swapping in another firm's name. If it still works, it isn't an answer.
- **Any questions for us?** Always have three. How does code get to production? What's the last thing that went wrong, and what changed? What would you change about working here?

## How to practise

1. **Write notes, not a script.** Learn the order of events and the numbers. A memorised script sounds like one, and falls apart when you're interrupted.
2. **Say it aloud, with a clock.** Reading in your head hides the parts that you can't explain.
3. **Record one and listen.** Count the "we"s, and how long it takes to reach your own part.
4. **Tell it to someone** who wasn't there. Ask them what you did. If they can't say, neither can the interviewer.

## Common mistakes

- **"We" all the way through.** Say what the team did once, then what you did.
- **No result.** If it never shipped, say what you learned from that.
- **Answering another question.** It's fine to say, "I don't have a good example of that. The closest is...".
- **Blaming people.** Describe what happened and leave the judging to them.
- **Talking for five minutes** because nobody stopped you.

## In an interview

It's fine to take a few seconds: "Let me think of a good example." Begin with one sentence that says where the story is going: "I'll tell you about a release that I broke, and how we changed our process afterwards." Then tell it, stop, and let them ask.
