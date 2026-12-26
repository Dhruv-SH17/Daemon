// Writes a Markdown summary of the site and the user's progress, for planning study time elsewhere.
// It has titles, times and progress, but no code, answers or solutions.
import { topicStats } from '../public/topics.js';
import { MINUTES } from './mocks.js';
import { lessonProgress, own, problemProgress } from './progress.js';
import { customEntries, drillReview } from './custom-reviews.js';
import { plan, quickSchedule } from './review.js';

const sum = (list) => list.reduce((a, b) => a + b, 0);
const hours = (minutes) => (minutes < 60 ? `${Math.round(minutes)} min` : `${(minutes / 60).toFixed(1)} h`);
const date = (at) => new Date(at).toLocaleDateString('en-GB', { weekday: 'short', day: 'numeric', month: 'short', year: 'numeric' });
const cell = (text) => String(text).replaceAll('|', '\\|');
const table = (head, rows) => [`| ${head.join(' | ')} |`, `|${head.map(() => '---').join('|')}|`, ...rows.map((r) => `| ${r.map(cell).join(' | ')} |`)].join('\n');
const DONE = new Set(['done', 'solved']);

// `tracks` and `path` (its stages) are what content.lessons() returns. The others are lists. `data` is the saved progress.
export function overview({ tracks, path = [], interviews = [], drills, problems, questions, exercises, stages, data, now = Date.now() }) {
  const code = (kind, list) => list.map((m) => ({ ...m, status: problemProgress(own(data[kind], m.slug)).status, minutes: m.estimatedMinutes ?? 20 }));
  const all = { drills: code('drills', drills), problems: code('problems', problems), exercises: code('debugging', exercises), stages: code('project', stages) };
  const drill = new Map(all.drills.map((d) => [d.slug, d]));
  const title = new Map(all.problems.map((p) => [p.slug, p.title]));
  const left = (list) => sum(list.filter((x) => !DONE.has(x.status)).map((x) => x.minutes));
  const count = (list) => `${list.filter((x) => DONE.has(x.status)).length} of ${list.length}`;

  // Reading counts until the lesson is started, since the site doesn't record it. A drill in two lessons counts once.
  const counted = new Set();
  const trackInfo = tracks.map((t) => {
    const lessons = t.lessons.map((l) => {
      const p = lessonProgress(l, data);
      const own = l.drills.map((d) => drill.get(d)).filter(Boolean);
      const fresh = own.filter((d) => !counted.has(d.slug));
      fresh.forEach((d) => counted.add(d.slug));
      const study = (p.status === 'new' ? l.minutes ?? 10 : 0) + (p.checkCount - p.checksRight) * MINUTES.check;
      return { ...l, ...p, own, total: (l.minutes ?? 10) + p.checkCount * MINUTES.check + sum(fresh.map((d) => d.minutes)), left: study + left(fresh) };
    });
    return { ...t, lessons, total: sum(lessons.map((l) => l.total)), left: sum(lessons.map((l) => l.left)) };
  });

  const asked = questions.map((q) => ({ ...q, attempts: own(data.mcq, q.id)?.attempts ?? [] }));
  const unanswered = asked.filter((q) => !q.attempts.length).length;
  const weak = [...topicStats(asked)].filter(([, s]) => s.weak).sort((a, b) => a[1].accuracy - b[1].accuracy);
  const review = plan([
    ...tracks.flatMap((t) => t.lessons).flatMap((l) => l.checks.map((c) => ({ type: 'check', schedule: quickSchedule(own(data.checks, c.id)?.attempts ?? []) }))),
    ...asked.map((q) => ({ type: 'question', schedule: quickSchedule(q.attempts) })),
    ...drills.map((d) => ({ type: 'drill', schedule: drillReview(data, d.slug) })),
    ...customEntries(data),
  ], now);

  const lessons = trackInfo.flatMap((t) => t.lessons);
  const summary = [
    ['Lessons, with their checks and drills', count(lessons), sum(trackInfo.map((t) => t.total)), sum(trackInfo.map((t) => t.left))],
    ['Coding problems', count(all.problems), sum(all.problems.map((p) => p.minutes)), left(all.problems)],
    ['Multiple choice questions', `${asked.length - unanswered} of ${asked.length} answered`, asked.length * MINUTES.question, unanswered * MINUTES.question],
    ['Debugging exercises', count(all.exercises), sum(all.exercises.map((p) => p.minutes)), left(all.exercises)],
    ['Trading system project (stages)', count(all.stages), sum(all.stages.map((p) => p.minutes)), left(all.stages)],
  ];
  const codeTable = (list, topics = true) => table(['Title', 'Minutes', 'Difficulty', ...(topics ? ['Topics'] : []), 'Status'],
    list.map((p) => [p.title + ({ python: ' (Python)', sql: ' (SQL)' }[p.language] ?? ''), p.minutes, p.difficulty, ...(topics ? [p.topics.join(', ')] : []), p.status]));
  const mocks = (data.mocks ?? []).filter((m) => m.finishedAt);

  return `# Interview prep overview

Made on ${date(now)} from Daemon, my local study site for C++ systems and quant developer interviews. Use it to plan my study time.

## How to use this for planning

- Times are targets for someone at interview pace. Something new to me can take 1.5 to 2 times as long.
- Each day starts with the reviews that are due, before anything new.
- A lesson is an explanation, then checks, then coding drills. Study them in the order under "Roadmap". The tables after it are by topic. Do a lesson before the problems it links to.
- Problems, debugging exercises and project stages need one unbroken session each. Lessons can be split between reading and drills.
- The site also has timed mock interviews: a coding screen, C++ and systems, probability, and a full interview.

## Progress

${table(['Part', 'Done', 'Total time', 'Time left'], summary.map(([a, b, c, d]) => [a, b, hours(c), hours(d)]))}

Total time left: about ${hours(sum(summary.map((r) => r[3])))}, not counting reviews and mock interviews.

- **Reviews due today:** ${review.quickDue} questions and ${review.drillsDue} drills${review.customDue ? `, and ${review.customDue} coding problems I chose to see again` : ''}. A session has at most 20 questions and 2 drills.
- **Reviews in the next days:** ${review.forecast.some((f) => f.count) ? review.forecast.filter((f) => f.count).map((f) => `${date(f.day)}: ${f.count}`).join(', ') : 'none yet'}
- **Weak topics in the questions:** ${weak.length ? weak.map(([t, s]) => `${t} (${Math.round(s.accuracy * 100)}% right recently)`).join(', ') : unanswered === asked.length ? 'not known yet, since no questions have been answered' : 'none at the moment'}
- **Mock interviews finished:** ${mocks.length}${mocks.length ? `, the last on ${date(Math.max(...mocks.map((m) => m.finishedAt)))}` : ''}

${path.length ? `## Roadmap

For a trading firm. The likeliest topics come first, and each lesson comes after the ones it needs.

${path.map((s, i) => `${i + 1}. **${s.title}:** ${s.lessons.map((l) => l.title).join(', ')}.${s.first ? ` If time is short, do these first: ${[...s.first.drills.map((d) => drill.get(d)?.title), ...s.first.problems.map((p) => title.get(p))].filter(Boolean).join(', ')}.` : ''}${interviews.filter((x) => s.lessons.some((l) => l.slug === x.after)).map((x) => ` ${x.type === 'puzzle' ? 'Puzzle' : 'Mock interview'} after ${s.lessons.find((l) => l.slug === x.after).title}: ${x.title}.`).join('')}`).join('\n')}

` : ''}## Lessons

${trackInfo.map((t) => `### ${t.title}: ${count(t.lessons)} done, ${hours(t.left)} left

${t.summary}

${table(['Lesson', 'Read', 'Checks right', 'Drills (minutes)', 'Then these problems', 'Time left', 'Status'], t.lessons.map((l) => [l.title, `${l.minutes ?? 10} min`, `${l.checksRight} of ${l.checkCount}`,
    l.own.map((d) => `${d.title} (${d.minutes}${d.status === 'solved' ? ', solved' : ''})`).join('; ') || '-', l.problems.map((p) => title.get(p)).filter(Boolean).join('; ') || '-', hours(l.left), l.status]))}`).join('\n\n')}

## Coding problems

${codeTable(all.problems)}

## Debugging exercises

Each is 300 to 500 lines of someone else's code to review, then fix.

${all.exercises.length ? codeTable(all.exercises) : 'None yet.'}

## Trading system project

One system built in stages, in this order.

${codeTable(all.stages)}

## Multiple choice questions by topic

${table(['Topic', 'Answered', 'Right recently'], [...topicStats(asked)].sort(([a], [b]) => a.localeCompare(b)).map(([t, s]) => [t, `${s.answered} of ${s.total}`, s.accuracy === null ? '-' : `${Math.round(s.accuracy * 100)}%`]))}
`;
}
