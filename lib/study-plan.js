// Works out what to study before an interview, from its date and the hours a day there are.
// Nothing but the date and the hours is saved. The rest is worked out each time, so the plan always fits what's been done.
import { lessonProgress, own } from './progress.js';
import { cameUp } from './real-interviews.js';
import { customEntries, drillReview } from './custom-reviews.js';
import { daysAfter, plan as reviews, quickSchedule } from './review.js';

// Times for someone meeting a topic for the first time. The site's own times are for interview pace.
const READING = 3; // times as long: reading it twice, trying the examples and writing notes
const CODING = 3, SHORTEST = 30; // times as long, with the mistakes and the looking things up, and never under half an hour
const CHECK = 5, QUESTION = 3; // minutes each, with reading why
const REVIEW = 2; // minutes for each question or check seen before
const OUTSIDE = 30; // minutes for a problem from somewhere else that's due for review
const BEGUN = 0.6; // of the time is left for code that's been submitted but doesn't pass yet
const GO_OVER = 20; // minutes to go over a mock interview afterwards
const TIMED = { coding: 75, systems: 55, maths: 25, research: 25, full: 105 }; // about how long each mock interview takes
const STORIES = 60;

const SPARE = 0.25; // of each later day, for the reviews due by then and for what takes longer than planned
const SPARE_TODAY = 0.1; // today's reviews are known
const PRACTICE = 0.25; // of the time is for whole problems, debugging and mock interviews
const NEW_A_DAY = 3; // lessons. More than that in a day doesn't stay in anyone's head
const LAST_DAY = 4; // with this many days or more, the last one has nothing new
const SMALLEST = 30; // minutes worth starting something for
const DAY = 86_400_000;

const sum = (list) => list.reduce((a, b) => a + b, 0);
const firstTry = (minutes) => Math.max(SHORTEST, minutes * CODING);

// Midnight at the start of a day written as 2026-01-31, or null if there's no such day.
export function dayFrom(text) {
  const [, y, m, d] = /^(\d{4})-(\d\d)-(\d\d)$/.exec(text) ?? [];
  const at = new Date(y, m - 1, d);
  return y && at.getMonth() === m - 1 && at.getDate() === Number(d) ? at.getTime() : null;
}

const tries = (data, kind, id) => own(data[kind], id)?.attempts ?? [];
const submissions = (data, kind, slug) => own(data[kind], slug)?.submissions ?? [];
const passed = (s) => s.status === 'accepted';

// Minutes of study done since midnight, by the same times as the plan.
function doneToday({ lessons, code, data, now }) {
  const from = daysAfter(now, 0);
  const today = (list) => list.some((x) => x.at >= from);
  let minutes = 0;
  for (const l of lessons) {
    const all = l.checks.map((c) => tries(data, 'checks', c.id)).filter((a) => a.length);
    if (all.length && all.every((a) => a[0].at >= from)) minutes += (l.minutes ?? 10) * READING;
    for (const a of all) if (today(a)) minutes += a[0].at >= from ? CHECK : REVIEW;
  }
  for (const { attempts } of Object.values(data.mcq ?? {})) if (today(attempts)) minutes += attempts[0].at >= from ? QUESTION : REVIEW;
  for (const [key, x] of code) {
    const all = submissions(data, ...key.split('/'));
    if (!today(all)) continue;
    const solved = all.find(passed), begun = all[0].at < from;
    if (!solved) minutes += begun ? 0 : firstTry(x.minutes) * (1 - BEGUN);
    else if (solved.at >= from) minutes += firstTry(x.minutes) * (begun ? BEGUN : 1);
    else if (today(all.filter(passed))) minutes += x.minutes;
  }
  for (const m of data.mocks ?? []) if (m.finishedAt >= from) minutes += m.minutes + GO_OVER;
  for (const p of data.puzzles ?? []) if (p.finishedAt >= from) minutes += Math.min(p.minutes, (p.finishedAt - Math.max(from, p.startedAt)) / 60_000) + GO_OVER; // one without a clock can be left open
  return minutes;
}

// Everything left to do, in groups with the most important first. Within a group it's in the order to study it, and
// `order` has the lessons with the most important first. Each lesson is followed by its questions and the code that uses it.
function ranked({ learn, code, places, questions, data }) {
  const lessons = learn.stages.flatMap((s) => s.lessons), at = new Map(lessons.map((l, i) => [l.slug, i]));
  const first = new Set(learn.stages.flatMap((s) => s.first?.drills ?? [])), placed = new Set();
  const unanswered = new Set(questions.filter((q) => !tries(data, 'mcq', q.id).length).map((q) => q.id));
  const once = (key) => !placed.has(key) && placed.add(key);

  const codeItem = (kind, slug, needs, type = kind) => {
    const x = code.get(`${kind}/${slug}`), all = submissions(data, kind, slug);
    return x && !all.some(passed) && once(`${kind}/${slug}`) ? [{ type, slug, title: x.title, href: `/${kind}/${slug}`, minutes: firstTry(x.minutes) * (all.length ? BEGUN : 1), needs }] : [];
  };
  const drills = (l, wanted) => l.drills.filter(wanted).flatMap((d) => codeItem('drills', d, [l.slug], 'drill'));
  // The one to do straight after the lesson.
  const firstDrill = (l) => { const d = l.drills.find((x) => first.has(x)) ?? l.drills[0]; return drills(l, (x) => x === d).map((i) => ({ ...i, with: l.slug })); };
  const questionItem = (l) => {
    const ids = l.questions.filter((q) => unanswered.has(q) && once(`mcq/${q}`));
    return ids.length ? [{ type: 'questions', slug: l.slug, title: `${ids.length} ${ids.length === 1 ? 'question' : 'questions'} on ${l.title}`, href: `/questions/practise?only=unanswered&ids=${ids.join(',')}`, minutes: ids.length * QUESTION, needs: [l.slug], with: l.slug }] : [];
  };
  // A lesson whose checks are all right is covered, whether or not its drills are done.
  const lessonItem = (l) => {
    const p = lessonProgress(l, data);
    if (p.checksRight === p.checkCount || !once(`lessons/${l.slug}`)) return [];
    return [{ type: 'lesson', slug: l.slug, title: l.title, href: `/learn/${l.slug}`, minutes: (p.status === 'new' ? (l.minutes ?? 10) * READING : 0) + (p.checkCount - p.checksRight) * CHECK, needs: learn.needs[l.slug] ?? [] }];
  };
  const withNeeds = (slugs) => {
    const all = new Set();
    const add = (s) => { if (!all.has(s) && at.has(s)) { all.add(s); (learn.needs[s] ?? []).forEach(add); } };
    slugs.forEach(add);
    return [...all].sort((a, b) => at.get(a) - at.get(b)).map((s) => lessons[at.get(s)]);
  };
  const interviewItem = (key, about) => {
    const i = places.find((p) => `${p.type}/${p.id}` === key);
    if (!i || i.done || !once(key)) return [];
    if (i.type === 'stories') return [{ type: 'interview', slug: key, title: i.title, href: '/mock/stories', minutes: STORIES, needs: [i.after] }];
    if (i.type === 'puzzle') return [{ type: 'puzzle', slug: key, title: i.title, href: `/puzzles#${i.id}`, minutes: i.minutes + GO_OVER, needs: i.needs }];
    // Real interviews ask things you haven't learnt, so half of the topics is enough.
    return [{ type: 'interview', slug: key, title: i.title, href: '/mock', minutes: (i.minutes ?? TIMED[i.id] ?? 60) + GO_OVER, needs: [], half: about, timed: true }];
  };
  const larger = (kind) => (learn.larger ?? []).filter((x) => x.kind === kind);
  const largerItem = ({ kind, slug, needs }) => codeItem(kind, slug, needs);
  // A problem comes after the last of the group's lessons that it practises.
  const group = ({ title, lessons: slugs, problems = [], debugging = [], interviews = [] }) => {
    const here = withNeeds(slugs), after = new Map();
    for (const p of problems) {
      const l = here.findLast((x) => x.problems.includes(p)) ?? here.at(-1);
      after.set(l, [...(after.get(l) ?? []), p]);
    }
    return { title, order: slugs, items: [
      ...here.flatMap((l) => [...lessonItem(l), ...questionItem(l), ...firstDrill(l), ...drills(l, (d) => first.has(d)), ...(after.get(l) ?? []).flatMap((p) => codeItem('problems', p, [l.slug], 'problem'))]),
      ...larger('debugging').filter((x) => debugging.includes(x.slug)).flatMap(largerItem),
      ...interviews.flatMap((i) => interviewItem(i, slugs)),
    ] };
  };

  // What the user was asked in a real interview comes before what's only likely, with what went worst first.
  const asked = [...cameUp(data)].filter(([slug, t]) => at.has(slug) && (t.badly || t.partly || t.times > 1))
    .sort(([, a], [, b]) => (b.badly * 3 + b.partly * 2 + b.well) - (a.badly * 3 + a.partly * 2 + a.well)).map(([slug]) => slug);
  const mine = group({ title: 'Came up in your interviews', lessons: asked });
  mine.items = [...again({ lessons, data }), ...mine.items].map((i) => ({ ...i, asked: ['lesson', 'again'].includes(i.type) && asked.includes(i.slug) }));
  return [
    mine,
    ...learn.priority.map(group),
    { title: 'Larger code', order: [], items: [...larger('debugging'), ...larger('project')].flatMap(largerItem) },
    group({ title: 'The rest of the roadmap', lessons: lessons.map((l) => l.slug), problems: learn.stages.flatMap((s) => s.first?.problems ?? []), interviews: places.map((p) => `${p.type}/${p.id}`) }),
    { title: 'More practice', order: [], items: lessons.flatMap((l) => drills(l, () => true)) },
  ].filter((g) => g.items.length);
}

// Lessons to read again, since a question on them went badly. Answering all of the checks after it was logged does it. An interview's id is the time it was added.
function again({ lessons, data }) {
  const since = new Map();
  for (const i of data.realInterviews ?? []) {
    for (const q of i.questions) if (q.result !== 'well') for (const l of q.lessons) since.set(l, Math.max(since.get(l) ?? 0, i.id));
  }
  return lessons.filter((l) => since.has(l.slug)).flatMap((l) => {
    const p = lessonProgress(l, data);
    const left = l.checks.filter((c) => !(tries(data, 'checks', c.id).at(-1)?.at >= since.get(l.slug)));
    return p.checksRight === p.checkCount && left.length ? [{ type: 'again', slug: l.slug, title: l.title, href: `/learn/${l.slug}`, minutes: (l.minutes ?? 10) + left.length * REVIEW, needs: [] }] : [];
  });
}

const ready = (i, known) => i.needs.every((n) => known.has(n)) && (!i.half || i.half.filter((l) => known.has(l)).length * 2 >= i.half.length);

// Takes the most important things that fit in `minutes`. A topic is a lesson with its questions and its first drill, and
// the lessons that it needs. Most of the time goes to those, and some is kept for whole problems and mock interviews.
function choose(groups, minutes, lessonsAtMost, covered) {
  const chosen = new Set(), known = new Set(covered);
  const all = groups.flatMap((g) => g.items);
  const lessons = new Map(all.filter((i) => i.type === 'lesson').map((i) => [i.slug, i]));
  const missing = (slug) => (known.has(slug) || !lessons.has(slug) ? [] : [...new Set([...lessons.get(slug).needs.flatMap(missing), lessons.get(slug)])]);
  let left = minutes, room = lessonsAtMost;
  const take = (items) => {
    items = items.filter((i) => !chosen.has(i));
    const cost = sum(items.map((i) => i.minutes)), fresh = items.filter((i) => i.type === 'lesson');
    if (cost > left || fresh.length > room) return;
    left -= cost;
    room -= fresh.length;
    for (const i of items) { chosen.add(i); if (i.type === 'lesson') known.add(i.slug); }
  };
  const topics = () => {
    for (const g of groups) {
      for (const i of g.items) if (i.type === 'again') take([i]);
      for (const slug of g.order) take([...missing(slug), ...all.filter((i) => i.with === slug)]);
    }
  };
  const others = (...types) => { for (const g of groups) for (const t of types) for (const i of g.items) if (i.type === t && ready(i, known)) take([i]); };
  left = minutes * (1 - PRACTICE);
  topics();
  left += minutes * PRACTICE;
  others('interview', 'debugging', 'problem', 'puzzle', 'project');
  topics();
  others('interview', 'debugging', 'problem', 'puzzle', 'questions', 'drill', 'project');
  return chosen;
}

// Shares the chosen things out over the days. Something long carries on the next day, except a timed interview.
// `over` is how many minutes there was no room for.
function share(items, rooms, covered) {
  const queue = items.map((item) => ({ item, left: item.minutes })), known = new Set(covered);
  const days = rooms.map((size) => {
    const here = [];
    let room = size, fresh = 0;
    const least = Math.min(SMALLEST, size / 2), extra = Math.min(15, size * 0.15);
    const fits = ({ item, left }) => {
      if (item.type === 'lesson' ? fresh >= NEW_A_DAY : !ready(item, known)) return false;
      return left <= room + extra || (item.timed ? !here.length && item.minutes > Math.max(...rooms) : room >= least);
    };
    for (let i; room > 0 && (i = queue.findIndex(fits)) >= 0;) {
      const next = queue[i], { item } = next;
      const minutes = next.left <= room + extra || item.timed ? next.left : room;
      here.push({ ...item, minutes, begun: next.left < item.minutes, more: minutes < next.left });
      if (item.type === 'lesson' && next.left === item.minutes) fresh++;
      next.left -= minutes;
      room -= minutes;
      if (next.left > 0) break;
      queue.splice(i, 1);
      if (item.type === 'lesson') known.add(item.slug);
    }
    return here;
  });
  return { days, over: sum(queue.map((q) => q.left)), missed: queue.map((q) => q.item) };
}

const view = ({ type, slug, title, href, minutes, asked, begun, more }) => ({ type, slug, title, href, minutes: Math.max(5, Math.round(minutes / 5) * 5), ...(asked && { asked }), ...(begun && { begun }), ...(more && { more }) });

// `learn` is what content.lessons() returns, `places` what interviewPlaces() returns, and the others are lists.
export function studyPlan({ learn, places, drills, problems, exercises = [], stages = [], questions, data, now = Date.now() }) {
  const { date, hours } = data.plan;
  const lessons = learn.stages.flatMap((s) => s.lessons);
  const code = new Map([['drills', drills], ['problems', problems], ['debugging', exercises], ['project', stages]]
    .flatMap(([kind, list]) => list.map((x) => [`${kind}/${x.slug}`, { title: x.title, minutes: x.estimatedMinutes ?? 20 }])));
  const days = Math.round((dayFrom(date) - daysAfter(now, 0)) / DAY); // rounded, since a day can have 23 or 25 hours

  const due = reviews([
    ...lessons.flatMap((l) => l.checks.map((c) => ({ type: 'check', schedule: quickSchedule(tries(data, 'checks', c.id)) }))),
    ...questions.map((q) => ({ type: 'question', schedule: quickSchedule(tries(data, 'mcq', q.id)) })),
    ...drills.map((d) => ({ type: 'drill', slug: d.slug, schedule: drillReview(data, d.slug) })),
    ...customEntries(data),
  ], now);
  const customMinutes = due.custom.map(({ item }) => code.get(`${item.kind}/${item.slug}`)?.minutes ?? OUTSIDE);
  const review = { questions: due.quick.length, drills: due.drills.length, custom: due.custom.length, minutes: Math.round(due.quick.length * REVIEW + sum(due.drills.map((d) => code.get(`drills/${d.slug}`).minutes)) + sum(customMinutes)) };

  const daily = hours * 60, done = doneToday({ lessons, code, data, now });
  const light = days >= LAST_DAY;
  const rooms = Array.from({ length: Math.max(0, light ? days - 1 : days) }, (_, i) => (i ? daily * (1 - SPARE) : Math.max(0, daily * (1 - SPARE_TODAY) - done - review.minutes)));
  const groups = ranked({ learn, code, places, questions, data });
  const covered = lessons.filter((l) => { const p = lessonProgress(l, data); return p.checksRight === p.checkCount; }).map((l) => l.slug);

  // Time is lost at the end of some days, so this asks for less until everything has a place.
  let chosen, shared;
  for (let minutes = sum(rooms), i = 0; i < 40; i++) {
    chosen = choose(groups, minutes, rooms.length * NEW_A_DAY, covered);
    shared = share(groups.flatMap((g) => g.items.filter((x) => chosen.has(x))), rooms, covered);
    if (!shared.over) break;
    minutes = Math.max(0, minutes - Math.max(5, shared.over / 2));
  }
  const missed = new Set(shared.missed.map((i) => `${i.type}/${i.slug}`));
  for (const i of shared.missed) chosen.delete(i);
  const schedule = shared.days.map((items, i) => ({ at: daysAfter(now, i), items: items.filter((x) => !missed.has(`${x.type}/${x.slug}`)).map(view) }));

  const isLeft = (g) => g.items.filter((i) => !chosen.has(i));
  const main = groups.filter((g) => g.title !== 'More practice');
  const count = (type) => [...chosen].filter((i) => i.type === type).length;
  return {
    date, hours, days, review, doneMinutes: Math.round(done),
    today: schedule[0]?.items ?? [],
    next: schedule[0]?.items.length ? null : schedule.flatMap((s) => s.items)[0] ?? null,
    schedule: [...schedule.slice(1).filter((s) => s.items.length), ...(light ? [{ at: daysAfter(now, days - 1), items: [], light: true }] : [])],
    counts: { lessons: count('lesson'), drills: count('drill'), problems: count('problem') + count('debugging') + count('project'), puzzles: count('puzzle'), interviews: count('interview') },
    // What there's no time for, apart from extra drills.
    leftOut: days > 0 ? main.map((g) => ({ title: g.title, items: isLeft(g).map(view) })).filter((g) => g.items.length) : [],
    hoursShort: days > 0 ? Math.round(sum(main.flatMap(isLeft).map((i) => i.minutes)) / 60) : 0,
  };
}
