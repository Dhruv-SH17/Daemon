// The tools that Claude gets through scripts/mcp.js. They only read: each call works on a copy of the progress in memory,
// so nothing here can change what's saved. Like the site, they keep back anything that would spoil an exercise:
// answers to questions not yet answered, solutions to code not yet solved, and all of it during a timed interview.
import path from 'node:path';
import { z } from 'zod';
import { topicStats } from '../public/topics.js';
import { createAnswers } from './answers.js';
import { createContent } from './content.js';
import { markNotes } from './findings.js';
import { createInterviews } from './interviews.js';
import { createMocks, MINUTES } from './mocks.js';
import { interviewPlaces } from './path.js';
import { lessonProgress, own, problemProgress } from './progress.js';
import { customEntries, drillReview } from './custom-reviews.js';
import { plan, quickSchedule } from './review.js';
import { studyPlan } from './study-plan.js';
import { cameUp, newestFirst } from './real-interviews.js';
import { readSnapshot } from './store.js';
import { createStories } from './stories.js';

export const INSTRUCTIONS = `Daemon is the user's own study site for C++ systems and quant developer interviews. These tools read its lessons and the user's progress. They can't change anything, so ask the user to do any work on the site itself, at http://localhost:4173.

Be a coach. Look at their code or answer before you comment on it. Give a hint before a full solution, unless they ask for the solution. If a tool says that something is unanswered or unsolved, don't give the answer away. Start with study_progress to see where they are.

The exception is when the user pastes the interviewer prompt from the site's Puzzles page. Then you're their interviewer, not a coach: follow that prompt, and use puzzle_interviewer and puzzle_code.`;

const KINDS = { drills: 'drills', problems: 'problems', debugging: 'exercises', project: 'stages' };
const ONE = { drills: 'drill', problems: 'problem', debugging: 'exercise', project: 'stage' };
const FENCE = { cpp: 'cpp', python: 'python', sql: 'sql' };

const sum = (list) => list.reduce((a, b) => a + b, 0);
const hours = (minutes) => (minutes < 60 ? `${Math.round(minutes)} min` : `${(minutes / 60).toFixed(1)} h`);
const when = (at) => new Date(at).toLocaleString('en-GB', { day: 'numeric', month: 'short', year: 'numeric', hour: '2-digit', minute: '2-digit' });
const cell = (text) => String(text).replaceAll('|', '\\|').replaceAll('\n', ' ');
const table = (head, rows) => [`| ${head.join(' | ')} |`, `|${head.map(() => '---').join('|')}|`, ...rows.map((r) => `| ${r.map(cell).join(' | ')} |`)].join('\n');
const code = (text, language = '') => `~~~~${language}\n${text.trimEnd()}\n~~~~`;
const join = (parts) => parts.flat().filter(Boolean).join('\n\n');
const fail = (_, message) => { throw new Error(message); };

export function createTools({ root, dataDir, now = Date.now }) {
  const content = createContent(root);
  const answers = createAnswers(fail);

  // Everything the tools need, read fresh for each call.
  async function open() {
    const store = readSnapshot(dataDir);
    const mocks = createMocks({ content, store, fail, views: { ...answers, answer: answers.checkAnswer } });
    const interviews = createInterviews({ dir: path.join(root, 'interviews'), store, fail, now });
    const puzzles = createInterviews({ dir: path.join(root, 'puzzles'), store, fail, now, puzzle: true });
    const stories = createStories({ file: path.join(root, 'behavioural', 'questions.json'), store, fail });
    const [learn, { mocks: timed }, { attempts: changing }, { attempts: puzzled }] = await Promise.all([content.lessons(), mocks.list(), interviews.list(), puzzles.list()]);
    const active = [...timed, ...changing, ...puzzled].find((a) => !a.finishedAt && a.deadline); // a puzzle can be taken without a clock
    return { store, data: store.read(), mocks, interviews, puzzles, puzzled, stories, learn, timed, changing, active, lessons: learn.stages.flatMap((s) => s.lessons) };
  }
  // An interview is only useful without help.
  function notDuringInterview({ active }) {
    if (active) fail(409, `The user is in a timed interview, "${active.title}", until ${when(active.deadline)}. This isn't available until it ends. Don't help with its questions: encourage them to finish it, then go over it with interview_results.`);
  }

  const status = (data, kind, slug) => problemProgress(own(data[kind], slug));
  const lastAttempt = (data, kind, slug) => own(data[kind], slug)?.submissions?.at(-1);
  const outcome = (s) => (s.status === 'accepted' ? 'solved' : s.status === 'compile_error' ? "didn't compile" : `${s.passed} of ${s.total} tests passed`);

  const question = (q, given, showAnswer) => {
    const mine = (i) => (i === given ? ' (their answer)' : '');
    if (!q.options) {
      return join([q.question + (q.unit ? ` (in ${q.unit})` : ''), given !== undefined && `Their answer: ${given}`, showAnswer && `Right answer: ${Number(q.answer.toPrecision(6))}\n\n${q.explanation}`]);
    }
    return join([q.question, q.options.map((o, i) => `- ${o.text}${mine(i)}${showAnswer && o.correct ? ' (right)' : ''}`).join('\n'), showAnswer && q.explanation]);
  };

  // ---------- Tools ----------

  async function progress() {
    const site = await open();
    const { data, learn, lessons } = site;
    const [drills, problems, exercises, stages, questions] = (await Promise.all([content.drills(), content.problems(), content.exercises(), content.stages(), content.questions()])).map((x) => x.list);
    const minutes = new Map([...drills.map((d) => [`drills/${d.slug}`, d.estimatedMinutes ?? 20]), ...problems.map((p) => [`problems/${p.slug}`, p.estimatedMinutes ?? 20])]);
    const unsolved = (kind, slugs) => sum([...new Set(slugs)].filter((s) => status(data, kind, s).status !== 'solved').map((s) => minutes.get(`${kind}/${s}`) ?? 0));
    const seen = new Map(lessons.map((l) => [l.slug, lessonProgress(l, data)]));
    const reading = (l) => { const p = seen.get(l.slug); return (p.status === 'new' ? l.minutes ?? 10 : 0) + (p.checkCount - p.checksRight) * MINUTES.check; };
    const count = (kind, list) => `${list.filter((x) => status(data, kind, x.slug).status === 'solved').length} of ${list.length}`;

    const asked = questions.map((q) => ({ ...q, attempts: own(data.mcq, q.id)?.attempts ?? [] }));
    const due = plan([
      ...lessons.flatMap((l) => l.checks.map((c) => ({ type: 'check', schedule: quickSchedule(own(data.checks, c.id)?.attempts ?? []) }))),
      ...asked.map((q) => ({ type: 'question', schedule: quickSchedule(q.attempts) })),
      ...drills.map((d) => ({ type: 'drill', schedule: drillReview(data, d.slug) })),
      ...customEntries(data),
    ], now());
    const weak = [...topicStats(asked)].filter(([, t]) => t.weak).sort((a, b) => a[1].accuracy - b[1].accuracy);
    const places = await interviewPlaces(learn, site);
    const next = lessons.find((l) => seen.get(l.slug).status !== 'done');
    const current = learn.stages.find((s) => s.lessons.includes(next));
    const upcoming = places.find((i) => i.type !== 'puzzle' && !i.done), puzzle = places.find((i) => i.type === 'puzzle' && !i.done);
    const started = [['drills', drills], ['problems', problems], ['debugging', exercises], ['project', stages]]
      .flatMap(([kind, list]) => list.filter((x) => status(data, kind, x.slug).status === 'attempted').map((x) => ({ kind, x, at: status(data, kind, x.slug).lastAt })))
      .sort((a, b) => b.at - a.at).slice(0, 10);
    const lessonAt = new Map(lessons.map((l) => [l.slug, l.title]));

    return join([
      `# Progress on ${when(now())}`,
      table(['Part', 'Done'], [
        ['Lessons', `${lessons.filter((l) => seen.get(l.slug).status === 'done').length} of ${lessons.length}`],
        ['Drills', count('drills', drills)], ['Coding problems', count('problems', problems)], ['Debugging exercises', count('debugging', exercises)],
        ['Project stages', count('project', stages)], ['Multiple choice questions answered', `${asked.filter((q) => q.attempts.length).length} of ${asked.length}`],
      ]),
      '## Next',
      [
        data.plan && `- **Their real interview:** ${data.plan.date}, with ${data.plan.hours} hours a day to study. \`study_plan\` has what to do each day.`,
        site.active && `- **In a timed interview now:** ${site.active.title}, until ${when(site.active.deadline)}`,
        `- **Reviews due today:** ${due.quickDue} questions and ${due.drillsDue} drills${due.customDue ? `, and coding problems they chose to see again: ${due.custom.map((c) => c.item.title).join(', ')}` : ''}`,
        next ? `- **Next lesson:** ${next.title} (\`${next.slug}\`)` : '- Every lesson is done',
        upcoming && `- **Next interview on the roadmap:** ${upcoming.title}, ${upcoming.left ? `after ${upcoming.left} more lessons` : 'which they are ready for'}`,
        puzzle && `- **Next puzzle on the roadmap:** ${puzzle.title}, ${puzzle.left ? `after ${puzzle.left} of the lessons it needs` : 'which they are ready for'}`,
        `- **Weak topics:** ${weak.length ? weak.map(([t, s]) => `${t} (${Math.round(s.accuracy * 100)}% right recently)`).join(', ') : 'none known yet'}`,
      ].filter(Boolean).join('\n'),
      started.length > 0 && `## Started but not solved, latest first\n\n${table(['Kind', 'Title', 'Slug', 'Last submission'], started.map(({ kind, x }) => { const s = lastAttempt(data, kind, x.slug); return [kind, x.title, x.slug, s ? `${outcome(s)}, ${when(s.at)}` : 'none yet']; }))}`,
      `## Roadmap\n\nStudied in this order. Times are at interview pace, so something new can take 1.5 to 2 times as long. The short version has every lesson, but only the drills and problems to do first.\n\n${table(['Stage', 'Lessons done', 'Short version left', 'Left with every drill'], learn.stages.map((s) => {
        const read = sum(s.lessons.map(reading)), first = unsolved('problems', s.first?.problems ?? []);
        return [s.title, `${s.lessons.filter((l) => seen.get(l.slug).status === 'done').length} of ${s.lessons.length}`,
          hours(read + first + unsolved('drills', s.first?.drills ?? [])), hours(read + first + unsolved('drills', s.lessons.flatMap((l) => l.drills)))];
      }))}`,
      current && `## Current stage: ${current.title}\n\n${table(['Lesson', 'Slug', 'Status', 'Checks right', 'Drills solved'], current.lessons.map((l) => { const p = seen.get(l.slug); return [l.title, l.slug, p.status, `${p.checksRight} of ${p.checkCount}`, `${p.drillsSolved} of ${p.drillCount}`]; }))}\n\nTo do first if time is short: ${[...(current.first?.drills ?? []), ...(current.first?.problems ?? [])].map((s) => `\`${s}\``).join(', ')}`,
      `## Interviews and puzzles on the roadmap\n\n${table(['Title', 'Kind', 'Comes after', 'Status'], places.map((i) => [i.title, i.type === 'puzzle' ? 'puzzle' : 'interview', lessonAt.get(i.after), i.done ? 'done' : i.left ? `${i.left} lessons to go first` : 'ready']))}`,
    ]);
  }

  async function dayByDay() {
    const site = await open();
    const { data, learn } = site;
    const [drills, problems, exercises, stages, questions] = (await Promise.all([content.drills(), content.problems(), content.exercises(), content.stages(), content.questions()])).map((x) => x.list);
    if (!data.plan) return "They haven't set an interview date. They can do that at the top of the dashboard, and the site then works out what to do each day.";
    const p = studyPlan({ learn, places: await interviewPlaces(learn, site), drills, problems, exercises, stages, questions, data, now: now() });
    if (p.days < 0) return `Their interview was on ${p.date}. They haven't set a new date.`;
    if (!p.days) return "Their interview is today. Nothing new: go over wrong answers and stories.";
    const items = (all) => all.map((i) => `- ${i.type}: ${i.title} (\`${i.slug}\`), ${i.minutes} minutes${i.asked ? ', on something they were asked in a real interview' : ''}${i.begun ? ', carrying on' : ''}${i.more ? ', part of it' : ''}`).join('\n');
    const due = p.review.questions + p.review.drills + p.review.custom;
    return join([
      `# Plan for the interview on ${p.date}, in ${p.days} days`,
      `${p.hours} hours a day. The times are for someone learning each topic for the first time, so don't suggest fitting in more. The plan is worked out again as they work.`,
      `## Today\n\nDone so far: about ${p.doneMinutes} minutes.`,
      due > 0 && `Reviews first: ${p.review.questions} questions and ${p.review.drills} drills${p.review.custom ? ` and ${p.review.custom} coding problems they chose to see again` : ''}, about ${p.review.minutes} minutes.`,
      p.today.length ? items(p.today) : p.next ? `Today's time is used up. The next thing is ${p.next.title}.` : 'Nothing new is left to do.',
      ...p.schedule.map((s) => `## ${new Date(s.at).toDateString()}\n\n${s.light ? 'Nothing new. Wrong answers, stories and notes, then rest.' : items(s.items)}`),
      p.leftOut.length > 0 && `## No time for (about ${p.hoursShort} hours)\n\n${p.leftOut.map((g) => `- ${g.title}: ${g.items.filter((i) => i.type === 'lesson').map((i) => i.title).join(', ') || `${g.items.length} exercises`}`).join('\n')}`,
    ]);
  }

  async function list({ kind, status: wanted, search = '', limit = 50 }) {
    const { data, lessons } = await open();
    const place = new Map();
    if (kind !== 'lessons') lessons.forEach((l) => (l[kind] ?? []).forEach((s) => place.has(s) || place.set(s, place.size)));
    const all = kind === 'lessons'
      ? lessons.map((l) => { const p = lessonProgress(l, data); return { ...l, status: p.status, row: [`${l.minutes ?? 10} to read`, p.status, `${p.checksRight} of ${p.checkCount} checks, ${p.drillsSolved} of ${p.drillCount} drills`] }; })
      : (await content[KINDS[kind]]()).list.map((x) => {
        const s = lastAttempt(data, kind, x.slug), state = status(data, kind, x.slug).status;
        return { ...x, status: state, row: [x.estimatedMinutes ?? '', state, `${x.difficulty}; ${x.topics.join(', ')}${s ? `; last: ${outcome(s)}` : ''}`] };
      }).sort((a, b) => (place.get(a.slug) ?? 1e9) - (place.get(b.slug) ?? 1e9));
    const states = { new: ['new'], started: ['started', 'attempted'], done: ['done', 'solved'] };
    const words = search.toLowerCase().split(/\s+/).filter(Boolean);
    const found = all.filter((x) => (!wanted || states[wanted].includes(x.status))
      && words.every((w) => `${x.slug} ${x.title} ${x.summary} ${(x.topics ?? []).join(' ')}`.toLowerCase().includes(w)));
    return join([
      `${found.length} found${found.length > limit ? `, the first ${limit} shown` : ''}, in roadmap order.`,
      found.length > 0 && table(['Title', 'Slug', 'Minutes', 'Status', 'Details', 'About'], found.slice(0, limit).map((x) => [x.title, x.slug, ...x.row, x.summary])),
    ]);
  }

  async function lesson({ slug }) {
    const site = await open();
    notDuringInterview(site);
    const { data, lessons } = site;
    const l = lessons.find((x) => x.slug === slug) ?? fail(404, `There's no lesson called "${slug}". Use find_material to search for it.`);
    const link = (kind) => l[kind].map((s) => `- \`${s}\` (${status(data, kind, s).status})`).join('\n');
    return join([
      `# ${l.title}`, l.text,
      own(data.notes, slug) && `# The user's own notes on this lesson\n\n${data.notes[slug].text}`,
      l.checks.length > 0 && ['# Checks', ...l.checks.map((c, i) => {
        const last = own(data.checks, c.id)?.attempts.at(-1);
        return `**${i + 1}.** ${last ? (last.correct ? '[Right]' : '[Wrong]') : '[Not answered yet, so the answer is kept back]'} ${question(c, last?.answer, Boolean(last))}`;
      })],
      l.drills.length > 0 && `# Drills\n\n${link('drills')}`,
      l.problems.length > 0 && `# Problems that use this\n\n${link('problems')}`,
    ]);
  }

  async function exercise({ kind, slug, submission }) {
    const site = await open();
    notDuringInterview(site);
    const x = await content[ONE[kind]](slug) ?? fail(404, `There's nothing called "${slug}" in ${kind}. Use find_material to search for it.`);
    const saved = own(site.data[kind], slug);
    const subs = saved?.submissions ?? [];
    const chosen = submission === undefined ? subs.at(-1) : subs.find((s) => s.id === submission) ?? fail(404, `There's no submission ${submission}. The numbers are: ${subs.map((s) => s.id).join(', ') || 'none'}`);
    const solved = status(site.data, kind, slug).status === 'solved';
    const lang = FENCE[x.meta.language];
    const draft = submission === undefined && saved?.draft && saved.draft.at > (chosen?.at ?? 0) && saved.draft.code !== chosen?.code ? saved.draft : null;
    const notes = kind === 'debugging' ? saved?.notes : null;
    const marked = notes?.compared ? markNotes(await x.findings(), notes.list) : null;
    return join([
      `# ${x.meta.title}`,
      `${x.meta.difficulty}, about ${x.meta.estimatedMinutes ?? 20} minutes, ${x.meta.language}. ${solved ? 'Solved.' : subs.length ? 'Not solved yet.' : 'Nothing submitted yet.'}`,
      await x.description(),
      subs.length > 1 && `## Submissions\n\n${table(['Number', 'Sent', 'Result'], subs.map((s) => [s.id, when(s.at), outcome(s)]))}`,
      chosen && submissionText(chosen, lang),
      draft && `## Their draft, saved ${when(draft.at)} and not submitted\n\n${code(draft.code, lang)}`,
      (kind === 'debugging' || (!chosen && !draft)) && `## The code they start from\n\n${code(await x.starter(), lang)}`,
      notes?.list.length > 0 && `## Their review notes\n\n${(marked?.notes ?? notes.list).map((n) => `- Line ${n.line}: ${n.text}${marked ? (n.matched ? ' (at a real problem)' : ' (not at a known problem)') : ''}`).join('\n')}`,
      marked && `## What's really wrong\n\n${marked.findings.map((f) => `- **${f.title}** (${f.kind}, lines ${f.lines.map((r) => r.join('-')).join(', ')}, ${f.found ? 'found' : 'missed'}): ${f.why}`).join('\n')}`,
      kind === 'debugging' && !marked && "They haven't compared their notes with the real list of problems yet, so it's kept back.",
      !solved && x.meta.hints.length > 0 && `## The site's hints\n\nGive these one at a time, and only if they want help.\n\n${x.meta.hints.map((t, i) => `${i + 1}. ${t}`).join('\n')}`,
      solved
        ? [`## Reference solution\n\n${code(await x.solution(), lang)}`, await x.editorial().then((t) => `## Editorial\n\n${t}`, () => '')]
        : "The reference solution and editorial are kept back until it's solved. The user can still open them on the site.",
    ]);
  }

  function submissionText(s, lang) {
    const r = s.result ?? { tests: [] };
    const failing = r.tests.filter((t) => t.status !== 'pass');
    const metrics = r.tests.flatMap((t) => t.metrics ?? []);
    return join([
      `## Submission ${s.id}: ${outcome(s)}, ${when(s.at)}`,
      code(s.code, lang),
      r.compiler && `Compiler output:\n\n${code(r.compiler)}`,
      r.warnings && `Warnings:\n\n${code(r.warnings)}`,
      failing.length > 0 && `Tests that didn't pass:\n\n${failing.map((t) => join([
        `**${t.name}** (${t.status}): ${t.message}`, t.stderr && code(t.stderr), t.source && `Line ${t.source.line} of the tests:\n\n${code(t.source.code, lang)}`])).join('\n\n')}`,
      metrics.length > 0 && `Measured: ${metrics.map((m) => `${m.name} ${m.value} ${m.unit}`).join(', ')}`,
    ]);
  }

  async function mistakes({ limit = 20 }) {
    const site = await open();
    notDuringInterview(site);
    const { data, lessons } = site;
    const wrong = [
      ...lessons.flatMap((l) => l.checks.map((c) => ({ q: c, from: `check in the lesson ${l.title} (\`${l.slug}\`)`, last: own(data.checks, c.id)?.attempts.at(-1), given: (a) => a.answer }))),
      ...(await content.questions()).list.map((q) => ({ q, from: `multiple choice, ${q.topic}`, last: own(data.mcq, q.id)?.attempts.at(-1), given: (a) => a.choice })),
    ].filter((x) => x.last && !x.last.correct).sort((a, b) => b.last.at - a.last.at);
    if (!wrong.length) return 'No questions or checks were last answered wrongly.';
    return join([
      `${wrong.length} last answered wrongly${wrong.length > limit ? `, the latest ${limit} shown` : ''}.`,
      ...wrong.slice(0, limit).map((x, i) => `**${i + 1}.** (${x.from}, ${when(x.last.at)}) ${question(x.q, x.given(x.last), true)}`),
    ]);
  }

  async function results({ type, id }) {
    const site = await open();
    const { timed, changing } = site;
    if (id === undefined) {
      const row = (t, title, a, score) => [t, a.id, title, when(a.startedAt), a.finishedAt ? score : 'in progress'];
      const rows = [
        ...timed.map((m) => row('mock', m.title, m, `${m.questionsRight} of ${m.questions} questions right, ${m.exercisesSolved} of ${m.exercises} exercises solved`)),
        ...changing.map((a) => row('changing', a.title, a, `${a.solved} of ${a.reached} parts solved`))];
      return rows.length ? `Ask again with a type and an id to see one in full.\n\n${table(['Type', 'Id', 'Interview', 'Started', 'Result'], rows)}` : 'No interviews have been taken yet.';
    }
    if (!type) fail(400, 'Give the type too: "mock" or "changing"');
    notDuringInterview(site);
    if (type === 'mock') {
      const m = await site.mocks.get(id);
      return join([
        `# ${m.title}, ${when(m.startedAt)}`,
        `${m.questionsRight} of ${m.questions} questions right, ${m.exercisesSolved} of ${m.exercises} exercises solved, in ${m.minutes} minutes.`,
        ...m.items.map((i, n) => {
          if (i.missing) return `**${n + 1}.** (no longer on the site)`;
          if (i.href) { const [, kind, slug] = i.href.split('/'); return `**${n + 1}.** ${i.title} (${i.difficulty}, ${kind}, \`${slug}\`): ${i.result ? outcome(i.result) : 'nothing submitted'}`; }
          const { result: r } = i;
          const q = { question: i.question, unit: i.unit, explanation: r.explanation, answer: r.answer, options: i.options?.map((text, k) => ({ text, correct: k === r.correctIndex })) };
          return `**${n + 1}.** [${i.answer === null ? 'Not answered' : i.correct ? 'Right' : 'Wrong'}] ${question(q, i.answer ?? undefined, true)}`;
        }),
        m.revisit?.length > 0 && `Lessons to go over: ${m.revisit.map((l) => `${l.title} (\`${l.slug}\`)`).join(', ')}`,
      ]);
    }
    const a = await site.interviews.get(id);
    return join([
      `# ${a.title}, ${when(a.startedAt)}`,
      `${a.solved} of ${a.reached} parts solved${a.unreached ? `. Parts not reached: ${a.unreached}` : ''}.`,
      ...a.rounds.map((r, n) => join([
        `## Part ${n + 1}: ${r.title} (${r.solved ? 'solved' : 'not solved'})`, r.given && 'It started from the reference code, because the part before was not solved.',
        r.prompt, r.code && `Their code:\n\n${code(r.code, 'cpp')}`,
        `The interviewer asked: ${r.ask}`, `Their answer: ${r.answer || 'none'}`, `A good answer covers:\n\n${r.points.map((p) => `- ${p}`).join('\n')}`,
        `Reference solution:\n\n${code(r.solution, 'cpp')}`, r.editorial])),
    ]);
  }

  // ---------- When Claude gives a puzzle as an interview ----------

  async function puzzleScript({ attempt }) {
    const { puzzles } = await open();
    return puzzles.script(attempt);
  }

  async function puzzleCode({ attempt }) {
    const { puzzles } = await open(), c = await puzzles.code(attempt);
    const numbered = c.code.trimEnd().split('\n').map((l, i) => `${String(i + 1).padStart(3)}  ${l}`).join('\n');
    return join([
      `# ${c.title}, part ${c.part}: ${c.partTitle}`,
      c.over ? 'The interview has ended on the site.' : c.minutesLeft === null ? "There's no clock." : `${c.minutesLeft} minutes left.`,
      c.answer && `Their notes before coding: ${c.answer}`,
      c.started ? `Their code, saved ${when(c.at)}:` : "They haven't changed the code yet. This part starts from:", code(numbered),
      c.sent ? `Last submission: ${outcome(c.sent)}, ${when(c.sent.at)}.${c.changedSince ? ' The code has changed since then.' : ''}${c.solved ? ' This part is solved.' : ''}` : 'Nothing has been submitted in this part.',
      c.failing.length > 0 && `What failed. Don't read this out: use it to choose an input for them to trace.\n\n${c.failing.map((f) => `- **${f.name}** ${cell(f.message)}`).join('\n')}`,
    ]);
  }

  async function stories() {
    const { themes, questions, stories: mine, practice } = await (await open()).stories.list();
    const theme = new Map(themes.map((t) => [t.id, t.title])), asked = new Map(questions.map((q) => [q.id, q.question])), title = new Map(mine.map((s) => [s.id, s.title]));
    const uncovered = themes.filter((t) => t.id !== 'motivation' && !mine.some((s) => s.themes.includes(t.id)));
    const rating = { 1: 'went badly', 2: 'went all right', 3: 'went well' };
    return join([
      mine.length ? '# Their stories' : 'No stories have been written yet.',
      ...mine.map((s) => join([`## ${s.title}`, `Themes: ${s.themes.map((t) => theme.get(t)).join(', ') || 'none'}. About ${s.seconds} seconds aloud.`,
        `**Situation:** ${s.situation}`, `**Action:** ${s.action}`, `**Result:** ${s.result}`, `**What they'd do differently:** ${s.lesson}`])),
      uncovered.length > 0 && `Themes without a story: ${uncovered.map((t) => t.title).join(', ')}`,
      practice.length > 0 && `# Practice, latest first\n\n${practice.slice(-20).reverse().map((p) => `- ${when(p.at)}: "${asked.get(p.question) ?? p.question}"${title.has(p.story) ? ` with "${title.get(p.story)}"` : ''}, ${p.seconds} seconds, ${rating[p.rating]}${p.note ? `. Note: ${p.note}` : ''}`).join('\n')}`,
      `# Questions on the site\n\n${questions.map((q) => `- **${q.question}** (${theme.get(q.theme)}) Good answers: ${q.points.join('; ')}. Avoid: ${q.avoid}`).join('\n')}`,
    ]);
  }

  async function realInterviews() {
    const { data, lessons } = await open();
    const logged = newestFirst(data.realInterviews), title = new Map(lessons.map((l) => [l.slug, l.title]));
    if (!logged.length) return "No real interviews have been logged yet. The user can add one on the site's Real interviews page.";
    const topics = [...cameUp(data)].filter(([slug]) => title.has(slug)).sort(([, a], [, b]) => b.times - a.times || b.badly - a.badly);
    return join([
      '# Their real interviews, newest first',
      ...logged.map((i) => join([`## ${i.firm}: ${i.round}, ${i.date}`, i.notes,
        ...i.questions.map((q, n) => join([`**${n + 1}.** ${q.text}`, `It went ${q.result}.${q.note ? ` Their note: ${q.note}` : ''}`,
          q.lessons.some((s) => title.has(s)) && `Lessons: ${q.lessons.filter((s) => title.has(s)).map((s) => `${title.get(s)} (\`${s}\`)`).join(', ')}`]))])),
      topics.length > 0 && `# What came up\n\n${table(['Lesson', 'Slug', 'Times', 'Went well', 'Partly', 'Badly'], topics.map(([slug, t]) => [title.get(slug), slug, t.times, t.well, t.partly, t.badly]))}`,
    ]);
  }

  const kinds = z.enum(Object.keys(KINDS));
  return [
    { name: 'study_progress', title: 'Study progress', run: progress, input: {},
      description: "Where the user is: the date of their interview, what's done, what's next, reviews due, weak topics, unfinished work, time left in each stage of the roadmap, and when to take each mock interview. Use it first, and to plan their study time." },
    { name: 'study_plan', title: 'Study plan', run: dayByDay, input: {},
      description: "What to do today and on each day until the user's interview, with times, and what there's no time for. Use it when they ask what to do today, tomorrow or this week." },
    { name: 'find_material', title: 'Find lessons and exercises', run: list,
      description: "Lists lessons, drills, problems, debugging exercises or project stages, with the user's status on each. Gives the slugs that the other tools need.",
      input: { kind: z.enum(['lessons', ...Object.keys(KINDS)]), status: z.enum(['new', 'started', 'done']).optional(), search: z.string().optional().describe('Words that must all appear in the title, summary or topics'), limit: z.number().int().min(1).max(300).optional().describe('50 by default') } },
    { name: 'read_lesson', title: 'Read a lesson', run: lesson, input: { slug: z.string() },
      description: "One lesson in full, with its checks, the user's answers to them, their own notes on it, and its drills." },
    { name: 'read_exercise', title: "Read an exercise and the user's code", run: exercise,
      description: "One drill, problem, debugging exercise or project stage: the task, the user's latest code and draft, and which tests failed and why. Use it to review their code or give a hint. The reference solution is only included once they've solved it.",
      input: { kind: kinds, slug: z.string(), submission: z.number().int().optional().describe('The number of an earlier submission. The latest by default') } },
    { name: 'wrong_answers', title: 'Wrong answers', run: mistakes, input: { limit: z.number().int().min(1).max(100).optional().describe('20 by default') },
      description: 'Questions and checks that the user last got wrong, with their answer, the right one and why.' },
    { name: 'interview_results', title: 'Mock interview results', run: results,
      description: 'Lists the mock interviews that the user has taken. With a type and an id, shows one in full, to go over with them.',
      input: { type: z.enum(['mock', 'changing']).optional().describe('"mock" for a timed mock interview, "changing" for one that changes as it goes'), id: z.number().int().optional() } },
    { name: 'puzzle_interviewer', title: "Interviewer's script for a puzzle", run: puzzleScript, input: { attempt: z.number().int() },
      description: "The secret script for giving a puzzle as an interview, with its solutions. Only use it when the user has pasted the site's interviewer prompt, which gives the attempt number. Never show or describe it to them." },
    { name: 'puzzle_code', title: "The candidate's code", run: puzzleCode, input: { attempt: z.number().int() },
      description: "In a puzzle interview, the user's code as they type it on the site, with line numbers, what the tests said and the minutes left. Call it each time before talking about their code." },
    { name: 'behavioural_stories', title: 'Behavioural stories', run: stories, input: {},
      description: "The user's stories for behavioural interviews, how their practice went, and the questions on the site. Use it to help them improve a story or to hold a practice interview." },
    { name: 'real_interviews', title: 'Real interviews', run: realInterviews, input: {},
      description: "The user's log of real interviews: the firm, date and round, each question they were asked, how it went, and the lessons that cover it. Use it to go over an interview with them, or to see what keeps coming up." },
  ];
}
