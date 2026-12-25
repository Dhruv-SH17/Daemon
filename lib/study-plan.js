// Works out what to study before an interview, from its date and the hours a day there are.
// Nothing but the date and the hours is saved. The rest is worked out each time, so the plan always fits what's been done.
import { MINUTES } from './mocks.js';
import { lessonProgress, own, problemProgress } from './progress.js';
import { daysAfter, drillSchedule, plan as reviews, quickSchedule } from './review.js';

const PACE = 1.5; // times are for someone at interview pace, and something new takes longer
const FOR_REVIEW = 0.15; // of each later day, since what will be due then isn't known yet
const REVIEW = 2; // minutes for each question or check
const TIMED = { coding: 75, systems: 55, maths: 25, research: 25, full: 105 }; // about how long each mock interview takes
const STORIES = 60;
const DAY = 86_400_000;

const sum = (list) => list.reduce((a, b) => a + b, 0);

// Midnight at the start of a day written as 2026-01-31, or null if there's no such day.
export function dayFrom(text) {
  const [, y, m, d] = /^(\d{4})-(\d\d)-(\d\d)$/.exec(text) ?? [];
  const at = new Date(y, m - 1, d);
  return y && at.getMonth() === m - 1 && at.getDate() === Number(d) ? at.getTime() : null;
}

// Minutes of study done since midnight.
function doneToday({ lessons, code, data, now }) {
  const from = daysAfter(now, 0);
  const today = (list) => list.filter((x) => x.at >= from);
  let minutes = 0;
  for (const l of lessons) {
    const tries = l.checks.map((c) => own(data.checks, c.id)?.attempts ?? []).filter((a) => a.length);
    if (tries.length && Math.min(...tries.map((a) => a[0].at)) >= from) minutes += (l.minutes ?? 10) * PACE;
    for (const a of tries) if (today(a).length) minutes += a[0].at >= from ? MINUTES.check * PACE : REVIEW;
  }
  for (const m of Object.values(data.mcq ?? {})) if (today(m.attempts).length) minutes += REVIEW;
  for (const [key, x] of code) {
    const [kind, slug] = key.split('/');
    const solved = (own(data[kind], slug)?.submissions ?? []).filter((s) => s.status === 'accepted');
    if (today(solved).length) minutes += x.minutes * (solved[0].at >= from ? PACE : 1);
  }
  for (const m of data.mocks ?? []) if (m.finishedAt >= from) minutes += m.minutes;
  return minutes;
}

// Everything left to do, in groups with the most important first. Within a group it's in the order to study it, and
// `order` has the lessons with the most important first.
function ranked({ learn, code, places, data }) {
  const lessons = learn.stages.flatMap((s) => s.lessons), at = new Map(lessons.map((l, i) => [l.slug, i]));
  const first = new Set(learn.stages.flatMap((s) => s.first?.drills ?? [])), placed = new Set();
  const once = (key) => !placed.has(key) && placed.add(key);
  const solved = (kind, slug) => problemProgress(own(data[kind], slug)).status === 'solved';

  const codeItem = (kind, slug, needs) => {
    const x = code.get(`${kind}/${slug}`);
    return x && !solved(kind, slug) && once(`${kind}/${slug}`) ? [{ type: kind.slice(0, -1), slug, title: x.title, href: `/${kind}/${slug}`, minutes: x.minutes * PACE, needs }] : [];
  };
  const drills = (l, wanted) => l.drills.filter(wanted).flatMap((d) => codeItem('drills', d, [l.slug]));
  // A lesson whose checks are all right is covered, whether or not its drills are done.
  const lessonItem = (l) => {
    const p = lessonProgress(l, data);
    if (p.checksRight === p.checkCount || !once(`lessons/${l.slug}`)) return [];
    return [{ type: 'lesson', slug: l.slug, title: l.title, href: `/learn/${l.slug}`, minutes: ((p.status === 'new' ? l.minutes ?? 10 : 0) + (p.checkCount - p.checksRight) * MINUTES.check) * PACE,
      needs: (learn.needs[l.slug] ?? []) }];
  };
  const withNeeds = (slugs) => {
    const all = new Set();
    const add = (s) => { if (!all.has(s) && at.has(s)) { all.add(s); (learn.needs[s] ?? []).forEach(add); } };
    slugs.forEach(add);
    return [...all].sort((a, b) => at.get(a) - at.get(b)).map((s) => lessons[at.get(s)]);
  };
  const interviewItem = (key) => {
    const i = places.find((p) => `${p.type}/${p.id}` === key);
    if (!i || i.done || !once(key)) return [];
    return [{ type: 'interview', slug: key, title: i.title, href: i.type === 'stories' ? '/mock/stories' : '/mock', minutes: i.minutes ?? TIMED[i.id] ?? STORIES, needs: [] }];
  };
  // A problem comes after the last of the group's lessons that it practises.
  const group = ({ title, lessons: slugs, problems, interviews }) => {
    const here = withNeeds(slugs);
    const after = new Map();
    for (const p of problems) {
      const l = here.findLast((x) => x.problems.includes(p)) ?? here.at(-1);
      after.set(l, [...(after.get(l) ?? []), p]);
    }
    return { title, order: slugs, items: [...here.flatMap((l) => [...lessonItem(l), ...drills(l, (d) => first.has(d)), ...(after.get(l) ?? []).flatMap((p) => codeItem('problems', p, [l.slug]))]), ...interviews.flatMap(interviewItem)] };
  };

  return [
    ...learn.priority.map(group),
    group({ title: 'The rest of the roadmap', lessons: lessons.map((l) => l.slug), problems: learn.stages.flatMap((s) => s.first?.problems ?? []), interviews: places.map((p) => `${p.type}/${p.id}`) }),
    { title: 'More practice', order: [], items: lessons.flatMap((l) => drills(l, () => true)) },
  ].filter((g) => g.items.length);
}

// Takes the most important things that fit in `minutes`: in each group the lessons first, each with any that it needs,
// then drills, then problems and interviews.
function choose(groups, minutes, covered) {
  const chosen = new Set(), known = new Set(covered);
  const lessons = new Map(groups.flatMap((g) => g.items).filter((i) => i.type === 'lesson').map((i) => [i.slug, i]));
  const missing = (slug) => (known.has(slug) || !lessons.has(slug) ? [] : [...new Set([...lessons.get(slug).needs.flatMap(missing), lessons.get(slug)])]);
  let left = minutes;
  for (const g of groups) {
    for (const slug of g.order) {
      const bundle = missing(slug), cost = sum(bundle.map((i) => i.minutes));
      if (cost > left) continue;
      left -= cost;
      for (const i of bundle) { chosen.add(i); known.add(i.slug); }
    }
    for (const types of [['drill'], ['interview', 'problem']]) {
      for (const item of g.items.filter((i) => types.includes(i.type))) {
        if (item.minutes > left || !item.needs.every((n) => known.has(n))) continue;
        left -= item.minutes;
        chosen.add(item);
      }
    }
  }
  return chosen;
}

const view = ({ needs, ...item }) => ({ ...item, minutes: Math.max(5, Math.round(item.minutes / 5) * 5) });

// `learn` is what content.lessons() returns, `places` what interviewPlaces() returns, and the others are lists.
export function studyPlan({ learn, places, drills, problems, exercises = [], stages = [], questions, data, now = Date.now() }) {
  const { date, hours } = data.plan;
  const lessons = learn.stages.flatMap((s) => s.lessons);
  const code = new Map([['drills', drills], ['problems', problems], ['debugging', exercises], ['project', stages]]
    .flatMap(([kind, list]) => list.map((x) => [`${kind}/${x.slug}`, { title: x.title, minutes: x.estimatedMinutes ?? 20 }])));
  const days = Math.round((dayFrom(date) - daysAfter(now, 0)) / DAY); // rounded, since a day can have 23 or 25 hours

  const due = reviews([
    ...lessons.flatMap((l) => l.checks.map((c) => ({ type: 'check', schedule: quickSchedule(own(data.checks, c.id)?.attempts ?? []) }))),
    ...questions.map((q) => ({ type: 'question', schedule: quickSchedule(own(data.mcq, q.id)?.attempts ?? []) })),
    ...drills.map((d) => ({ type: 'drill', slug: d.slug, schedule: drillSchedule(own(data.drills, d.slug)?.submissions ?? []) })),
  ], now);
  const review = { questions: due.quick.length, drills: due.drills.length, minutes: Math.round(due.quick.length * REVIEW + sum(due.drills.map((d) => code.get(`drills/${d.slug}`).minutes))) };

  const daily = hours * 60, later = daily * (1 - FOR_REVIEW);
  const done = doneToday({ lessons, code, data, now });
  const today = Math.max(0, daily - done - review.minutes);
  const groups = ranked({ learn, code, places, data });
  const covered = lessons.filter((l) => { const p = lessonProgress(l, data); return p.checksRight === p.checkCount; }).map((l) => l.slug);
  const chosen = days > 0 ? choose(groups, today + (days - 1) * later, covered) : new Set();

  // Fills one day after another. Something that mostly fits goes in, since nobody stops at the exact minute.
  const schedule = Array.from({ length: Math.max(days, 0) }, (_, i) => ({ at: daysAfter(now, i), room: i ? later : today, items: [] }));
  let d = 0;
  for (const g of groups) {
    for (const item of g.items.filter((i) => chosen.has(i))) {
      while (d < schedule.length - 1 && schedule[d].room < item.minutes / 2 && (schedule[d].items.length || schedule[d].room < Math.min(15, daily / 2))) d++;
      schedule[d].room -= item.minutes;
      schedule[d].items.push(item);
    }
  }

  const isLeft = (g) => g.items.filter((i) => !chosen.has(i));
  const main = groups.filter((g) => g.title !== 'More practice');
  const count = (type) => [...chosen].filter((i) => i.type === type).length;
  return {
    date, hours, days, review, doneMinutes: Math.round(done),
    today: (schedule[0]?.items ?? []).map(view),
    next: chosen.size && !schedule[0]?.items.length ? view(schedule.flatMap((s) => s.items)[0]) : null,
    schedule: schedule.slice(1).filter((s) => s.items.length).map((s) => ({ at: s.at, items: s.items.map(view) })),
    counts: { lessons: count('lesson'), drills: count('drill'), problems: count('problem'), interviews: count('interview') },
    // What there's no time for, apart from extra drills.
    leftOut: days > 0 ? main.map((g) => ({ title: g.title, items: isLeft(g).map(view) })).filter((g) => g.items.length) : [],
    hoursShort: days > 0 ? Math.round(sum(main.flatMap(isLeft).map((i) => i.minutes)) / 60) : 0,
  };
}
