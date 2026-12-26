import assert from 'node:assert/strict';
import path from 'node:path';
import test from 'node:test';
import { createContent } from './content.js';
import { dayFrom, studyPlan } from './study-plan.js';

const now = new Date(2026, 2, 20, 9).getTime(); // the clocks go forward on the 29th in the UK
const content = createContent(path.join(import.meta.dirname, '..'));
const [learn, ...rest] = await Promise.all([content.lessons(), content.drills(), content.problems(), content.questions(), content.exercises(), content.stages()]);
const [drills, problems, questions, exercises, stages] = rest.map((x) => x.list);
const lessons = learn.stages.flatMap((s) => s.lessons);
const places = learn.interviews.map((i) => ({ ...i, title: i.id, done: false, ...(i.type === 'puzzle' && { minutes: 45, needs: [i.after] }) }));
const make = (date, hours, data = {}, at = now) => studyPlan({ learn, places, drills, problems, questions, exercises, stages, data: { problems: {}, mcq: {}, ...data, plan: { date, hours } }, now: at });
const items = (p) => [...p.today, ...p.schedule.flatMap((s) => s.items)];
const minutes = (list) => list.reduce((s, i) => s + i.minutes, 0);
const right = (l, at) => Object.fromEntries(l.checks.map((c) => [c.id, { attempts: [{ at, correct: true }] }]));

test('a plan fits its time, and every lesson comes after the ones it needs', () => {
  for (const [date, days, hours] of [['2026-03-21', 1, 1], ['2026-03-23', 3, 2], ['2026-04-03', 14, 2], ['2026-04-20', 31, 4], ['2026-07-20', 122, 3]]) {
    const p = make(date, hours), all = items(p);
    assert.equal(p.days, days);
    assert.ok(minutes(all) <= days * hours * 60, date);
    for (const list of [p.today, ...p.schedule.map((s) => s.items)]) assert.ok(list.length === 1 || minutes(list) <= hours * 60, `${date}: a day is too full`);
    assert.ok(p.schedule.every((s) => s.at < dayFrom(date)));
    const started = all.filter((i) => !i.begun);
    assert.equal(new Set(started.map((i) => `${i.type}/${i.slug}`)).size, started.length, 'something is there twice');
    assert.equal(all.filter((i) => i.begun).length, all.filter((i) => i.more).length, 'something is left half done');
    const seen = new Set();
    for (const i of all) {
      if (i.type === 'lesson') { for (const n of learn.needs[i.slug] ?? []) assert.ok(seen.has(n), `${date}: ${i.slug} before ${n}`); seen.add(i.slug); }
      if (i.type === 'drill') assert.ok(lessons.some((l) => seen.has(l.slug) && l.drills.includes(i.slug)), `${date}: ${i.slug} has no lesson`);
    }
  }
});

test('little time goes to the likeliest topics, and plenty covers the whole roadmap', () => {
  const short = items(make('2026-04-03', 2)).map((i) => i.slug);
  for (const s of ['object-lifetime', 'smart-pointers', 'complexity-and-hashing', 'memory-hierarchy', 'threads-and-races']) assert.ok(short.includes(s), s);
  assert.ok(!short.includes('black-scholes-and-greeks'));
  const long = make('2026-12-20', 4);
  assert.equal(items(long).filter((i) => i.type === 'lesson' && !i.begun).length, lessons.length);
  assert.deepEqual([long.leftOut, long.hoursShort], [[], 0]);
  const middle = make('2026-04-03', 2);
  assert.equal(items(middle).filter((i) => i.type === 'lesson' && !i.begun).length + middle.leftOut.flatMap((g) => g.items).filter((i) => i.type === 'lesson').length, lessons.length);
  assert.ok(middle.hoursShort > 20);
});

test('work that is done leaves the plan, and today shrinks by the time it took', () => {
  const l = lessons.find((x) => x.slug === 'object-lifetime');
  const before = make('2026-04-03', 2), after = make('2026-04-03', 2, { checks: right(l, now - 1000) });
  assert.ok(items(before).some((i) => i.type === 'lesson' && i.slug === l.slug) && !items(after).some((i) => i.type === 'lesson' && i.slug === l.slug));
  assert.ok(after.doneMinutes >= 40 && after.today.reduce((s, i) => s + i.minutes, 0) < before.today.reduce((s, i) => s + i.minutes, 0));
  const all = Object.assign({}, ...lessons.slice(0, 3).map((x) => right(x, now - 1000)));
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

test('something new gets the time it takes the first time', () => {
  const p = make('2026-04-03', 2), all = items(p);
  const whole = (type, slug) => minutes(all.filter((i) => i.type === type && i.slug === slug));
  assert.ok(p.counts.lessons >= 6 && p.counts.lessons <= 12, `${p.counts.lessons} lessons in 14 days`);
  for (const i of all) {
    if (i.type === 'lesson') assert.ok(whole('lesson', i.slug) >= 35, i.slug);
    if (['drill', 'problem'].includes(i.type)) assert.ok(whole(i.type, i.slug) >= 30, i.slug);
  }
  const topic = lessons.find((l) => l.slug === 'object-lifetime');
  assert.ok(whole('lesson', topic.slug) + whole('questions', topic.slug) + whole('drill', 'scope-guard') >= 90);
  assert.deepEqual([p.schedule.at(-1).light, p.schedule.at(-1).items, p.schedule.at(-1).at], [true, [], dayFrom('2026-04-02')]);
  for (const s of make('2026-04-03', 12).schedule) assert.ok(s.items.filter((i) => i.type === 'lesson' && !i.begun).length <= 3);
  // No mock interview until half of what it's about has been covered.
  const order = items(make('2026-04-03', 8)), mock = order.findIndex((i) => i.slug === 'mock/coding'), seen = order.slice(0, mock).filter((i) => i.type === 'lesson').map((i) => i.slug);
  assert.ok(mock > 0 && learn.priority[0].lessons.filter((l) => seen.includes(l)).length >= learn.priority[0].lessons.length / 2);
});

test('questions, debugging and the project are in the plan', () => {
  const p = items(make('2026-12-20', 4));
  const ids = p.filter((i) => i.type === 'questions' && !i.begun).flatMap((i) => new URLSearchParams(i.href.split('?')[1]).get('ids').split(','));
  assert.deepEqual([ids.length, new Set(ids).size], [questions.length, questions.length]);
  for (const [type, list] of [['debugging', exercises], ['project', stages]]) assert.deepEqual(new Set(p.filter((i) => i.type === type).map((i) => i.slug)), new Set(list.map((x) => x.slug)));
});

test('puzzles are in the plan, each after the lessons it needs', () => {
  const all = items(make('2026-12-20', 4)), puzzles = all.filter((i) => i.type === 'puzzle');
  assert.deepEqual(new Set(puzzles.map((i) => i.slug)), new Set(places.filter((i) => i.type === 'puzzle').map((i) => `puzzle/${i.id}`)));
  for (const p of places.filter((i) => i.type === 'puzzle')) assert.ok(all.findIndex((i) => i.slug === p.after) < all.findIndex((i) => i.slug === `puzzle/${p.id}`), p.id);
  const at = now - 60_000, done = make('2026-04-03', 4, { puzzles: [{ slug: 'candles', startedAt: at - 30 * 60_000, minutes: 45, finishedAt: at }] });
  assert.equal(done.doneMinutes, 50); // half an hour, and 20 minutes to go over it
});

test('what went badly in a real interview comes first', () => {
  const log = (slug, result) => [{ id: dayFrom('2026-03-18'), date: '2026-03-18', firm: 'X', round: '', notes: '', questions: [{ text: 'q', result, note: '', lessons: [slug] }] }];
  const p = make('2026-04-03', 2, { realInterviews: log('graphs', 'badly') });
  assert.ok(!items(make('2026-04-03', 2)).some((i) => i.slug === 'graphs'));
  assert.ok(p.schedule.concat({ items: p.today }).some((s) => s.items.some((i) => i.slug === 'graphs' && i.asked)));
  const l = lessons.find((x) => x.slug === 'graphs');
  const seen = (at, result = 'badly') => items(make('2026-04-03', 2, { checks: right(l, at), realInterviews: log('graphs', result) })).filter((i) => i.type === 'again').length;
  assert.deepEqual([seen(now - 20 * 86_400_000), seen(now - 1000), seen(now - 20 * 86_400_000, 'well')], [1, 0, 0]);
  assert.doesNotThrow(() => make('2026-04-03', 2, { realInterviews: log('no-longer-here', 'badly') }));
});

test('only real dates are accepted', () => {
  assert.equal(dayFrom('2026-02-28'), new Date(2026, 1, 28).getTime());
  for (const d of ['2026-02-30', '2026-13-01', '26-01-01', '', '2026-1-1', 'tomorrow']) assert.equal(dayFrom(d), null, d);
});
