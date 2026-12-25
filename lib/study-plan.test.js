import assert from 'node:assert/strict';
import path from 'node:path';
import test from 'node:test';
import { createContent } from './content.js';
import { dayFrom, studyPlan } from './study-plan.js';

const now = new Date(2026, 2, 20, 9).getTime(); // the clocks go forward on the 29th in the UK
const content = createContent(path.join(import.meta.dirname, '..'));
const [learn, ...rest] = await Promise.all([content.lessons(), content.drills(), content.problems(), content.questions()]);
const [drills, problems, questions] = rest.map((x) => x.list);
const lessons = learn.stages.flatMap((s) => s.lessons);
const places = learn.interviews.map((i) => ({ ...i, title: i.id, done: false }));
const make = (date, hours, data = {}, at = now) => studyPlan({ learn, places, drills, problems, questions, data: { problems: {}, mcq: {}, ...data, plan: { date, hours } }, now: at });
const items = (p) => [...p.today, ...p.schedule.flatMap((s) => s.items)];
const right = (l, at) => Object.fromEntries(l.checks.map((c) => [c.id, { attempts: [{ at, correct: true }] }]));

test('a plan fits its time, and every lesson comes after the ones it needs', () => {
  for (const [date, days, hours] of [['2026-03-21', 1, 1], ['2026-03-23', 3, 2], ['2026-04-03', 14, 2], ['2026-04-20', 31, 4], ['2026-07-20', 122, 3]]) {
    const p = make(date, hours), all = items(p);
    assert.equal(p.days, days);
    assert.ok(all.reduce((s, i) => s + i.minutes, 0) <= days * hours * 60 * 1.1, date);
    assert.ok(p.schedule.every((s) => s.at < dayFrom(date)));
    assert.equal(new Set(all.map((i) => i.href + i.title)).size, all.length, 'something is there twice');
    const seen = new Set();
    for (const i of all) {
      if (i.type === 'lesson') { for (const n of learn.needs[i.slug] ?? []) assert.ok(seen.has(n), `${date}: ${i.slug} before ${n}`); seen.add(i.slug); }
      if (i.type === 'drill') assert.ok(lessons.some((l) => seen.has(l.slug) && l.drills.includes(i.slug)), `${date}: ${i.slug} has no lesson`);
    }
  }
});

test('little time goes to the likeliest topics, and plenty covers the whole roadmap', () => {
  const short = items(make('2026-03-23', 2)).map((i) => i.slug);
  for (const s of ['object-lifetime', 'smart-pointers', 'complexity-and-hashing', 'memory-hierarchy', 'threads-and-races']) assert.ok(short.includes(s), s);
  assert.ok(!short.includes('black-scholes-and-greeks'));
  const long = make('2026-07-20', 3);
  assert.equal(items(long).filter((i) => i.type === 'lesson').length, lessons.length);
  assert.deepEqual([long.leftOut, long.hoursShort], [[], 0]);
  const middle = make('2026-04-03', 2);
  assert.equal(items(middle).filter((i) => i.type === 'lesson').length + middle.leftOut.flatMap((g) => g.items).filter((i) => i.type === 'lesson').length, lessons.length);
  assert.ok(middle.hoursShort > 20);
});

test('work that is done leaves the plan, and today shrinks by the time it took', () => {
  const l = lessons.find((x) => x.slug === 'object-lifetime');
  const before = make('2026-04-03', 2), after = make('2026-04-03', 2, { checks: right(l, now - 1000) });
  assert.ok(before.today.some((i) => i.slug === l.slug) && !items(after).some((i) => i.slug === l.slug));
  assert.ok(after.doneMinutes >= 25 && after.today.reduce((s, i) => s + i.minutes, 0) < before.today.reduce((s, i) => s + i.minutes, 0));
  const all = Object.assign({}, ...lessons.slice(0, 8).map((x) => right(x, now - 1000)));
  const full = make('2026-04-03', 2, { checks: all });
  assert.deepEqual(full.today, []);
  assert.ok(full.next.href);
});

test('reviews come off today, and the interview day has nothing new', () => {
  const l = lessons.find((x) => x.slug === 'counting');
  const p = make('2026-04-03', 1, { checks: right(l, now - 5 * 86_400_000) });
  assert.equal(p.review.questions, l.checks.length);
  assert.ok(p.today.reduce((s, i) => s + i.minutes, 0) <= 60);
  const day = make('2026-03-20', 2);
  assert.deepEqual([day.days, day.today, day.schedule, day.leftOut], [0, [], [], []]);
  assert.equal(make('2026-03-18', 2).days, -2);
});

test('only real dates are accepted', () => {
  assert.equal(dayFrom('2026-02-28'), new Date(2026, 1, 28).getTime());
  for (const d of ['2026-02-30', '2026-13-01', '26-01-01', '', '2026-1-1', 'tomorrow']) assert.equal(dayFrom(d), null, d);
});
