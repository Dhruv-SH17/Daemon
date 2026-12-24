# Rules
Ask me anything you need to clarify before starting.

# Your Task
You are to create an interview prep platform specifically for C++ systems engineering positions and Quantitative developemnt roles at HFT firms or Banks.

# scope
30 In depth coding questions with test cases and a judge covering the most important concepts required for these roles, from memory management, to CPU knowledge to data structures and algorithms, to specific C++ features and quirks. Anything you can find.

100 multiple choice questions on the same topics with explanations written out if the wrong answer is given.

# Coding Questions

If an online compiler isn't viable, then I will run the code on my computer and submit online which you can then check. This is not a distributed public site, this is for personal use only.

For each coding question you will provide a starting point (like leedcode does or getcracked.io does) and clear constraints and requirements for my answer. In the description of the Question, you will also explain how this links to real development or interview questions.

Along with these questions, you can link leetcode or other questions that relate to that specific topic and I can use to get extra practice on said topic if i wish to do so.

# Multiple choice questions

Multiple choice questions will be a separate section on the site, which I can open to run through questions. Save the questions that have been answered already, so I don't keep having to start from 0. keep a list of questions I got wrong.

# research

Before getting started, you will research what domain knowledge is required for these roles, what the expectations are, and build your questions around those topics.

# development

As much as possible try and use multiple agents to write code and design parts of the site that can be written simultaneously. I assume you can write multiple questions at the same time with agents rather than having to do them one by one.

# To-Do still

In the order they should be built:

1. [x] **Spaced review:** bring back checks, questions and drills after a few days, then weeks, with the ones I missed first.
2. [ ] **One large project:** connect a feed handler, order book, strategy, risk checks and order gateway, then replay market data through it and measure the latency. Started: see "Where the project stands" below.
3. [ ] **Debugging and code review:** unfamiliar code of 300 to 500 lines with a slow path, a race or a bad design to find.
4. [ ] **Python and data work:** a Python judge, then problems on pandas, NumPy and cleaning tick data.
5. [ ] **Statistics and research basics:** lessons on regression, overfitting, backtesting mistakes and time series.
6. [ ] **Interviews that change as I go:** follow-ups such as "now make it thread-safe" or "now it has to handle 10 times the volume".

## Where the project stands

Six stages in `project/`, judged on the site like problems. Each stage is compiled with the accepted code from the stages before it, or the reference code if there's none.

- Done: the shared headers (`types.hpp`, and `exchange.hpp`, a simulated exchange), a reference `solution.hpp` and `meta.json` (without hints) for every stage, and stage support in the judge, `lib/project.js` and `scripts/validate.js`.
- Tested: stages 1 to 5 together, with `project/simulate.cpp`. Over 20 random markets with lost packets, positions and cash matched the exchange. Stage 6, `threads-and-latency`, has only been compiled, not run.
- Still to do for each stage: `description.md`, `starter.hpp`, `tests.cpp`, `editorial.md`, hints and at least 2 files in `wrong/`. Until then, a full `npm run validate` reports the six stages as unfinished.
- Still to do on the site: a Project page, the `project` kind in `server.js` and `lib/content.js`, passing earlier code to the judge, and a script to export the finished system as its own repository with CMake.
- Two agents can write the stages at the same time: 1 to 3, and 4 to 6. The interfaces are fixed by the reference code.

Things to do outside the site:

- [ ] A mock interview with a real person every week or two.
- [ ] Read or contribute to a serious C++ project, and be ready to explain my choices.
- [ ] Prepare short stories about past work and why I want this role.
