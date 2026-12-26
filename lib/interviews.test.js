import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { after, beforeEach, test } from 'node:test';
import { createInterviews } from './interviews.js';

const root = fs.mkdtempSync(path.join(os.tmpdir(), 'interviews-'));
after(() => fs.rmSync(root, { recursive: true, force: true }));
const write = (file, text) => {
  fs.mkdirSync(path.dirname(path.join(root, file)), { recursive: true });
  fs.writeFileSync(path.join(root, file), typeof text === 'string' ? text : JSON.stringify(text));
};
write('alerts/meta.json', { title: 'Alerts', summary: 'Fire alerts' });
for (const n of [1, 2]) {
  write(`alerts/${n}/meta.json`, { title: `Round ${n}`, minutes: 10, ask: 'Why?', points: ['Because'], hints: ['one', 'two'] });
  for (const f of ['prompt.md', 'tests.cpp', 'solution.hpp', 'editorial.md']) write(`alerts/${n}/${f}`, `${f} ${n}`);
}
write('alerts/1/starter.hpp', 'starter');
write('puzzles/coins/meta.json', { title: 'Coins', summary: 'Weigh them', know: [{ what: 'Arrays', lessons: ['arrays'] }] });
for (const n of [1, 2]) {
  write(`puzzles/coins/${n}/meta.json`, { title: `Round ${n}`, minutes: 10, ask: 'Why?', points: ['Because'], clarify: [{ q: 'How many?', a: `${n}` }] });
  for (const f of ['prompt.md', 'tests.cpp', 'solution.hpp', 'editorial.md']) write(`puzzles/coins/${n}/${f}`, `${f} ${n}`);
}
write('puzzles/coins/1/starter.hpp', 'starter');
write('puzzles/vague/meta.json', { title: 'Vague', summary: "Doesn't say what to know" });
write('broken/meta.json', { title: 'Broken', summary: 'Has no rounds' });

let clock, data, interviews, puzzles;
beforeEach(() => {
  clock = 1000;
  data = {};
  const store = { read: () => structuredClone(data), update: (fn) => { const copy = structuredClone(data); const result = fn(copy); data = copy; return result; } };
  const fail = (status, message) => { throw Object.assign(new Error(message), { status }); };
  interviews = createInterviews({ dir: root, store, now: () => clock, fail });
  puzzles = createInterviews({ dir: path.join(root, 'puzzles'), store, now: () => clock, fail, puzzle: true });
});
const submit = (id, round, status, code, at = clock) => {
  const passed = status === 'accepted' ? 2 : 1;
  return interviews.record(data, id, round, { at, code, status, passed, total: 2 });
};
const minutes = (n) => n * 60_000;

test('lists complete interviews, and reports the others without giving away the follow-ups', async () => {
  const { interviews: list, issues } = await interviews.list();
  assert.deepEqual(list, [{ slug: 'alerts', title: 'Alerts', summary: 'Fire alerts', topics: [], minutes: 20 }]);
  assert.match(issues.join(), /broken.*two or more rounds/);
});

test('accepted code carries over to the next round', async () => {
  const { id } = await interviews.start('alerts');
  let view = await interviews.get(id);
  assert.equal(view.code, 'starter');
  assert.equal(view.rounds.length, 1);
  assert.ok(!('solution' in view.rounds[0]) && !('points' in view.rounds[0]) && !('unreached' in view));
  submit(id, 0, 'accepted', 'mine');
  submit(id, 0, 'failed', 'a later experiment');
  await interviews.next(id, { round: 0 });
  view = await interviews.get(id);
  assert.equal(view.code, 'mine');
  assert.equal(view.rounds[1].given, false);
  assert.equal(view.last, true);
});

test('moving on without solving a round gives its reference solution', async () => {
  const { id } = await interviews.start('alerts');
  submit(id, 0, 'failed', 'mine');
  await interviews.next(id, { round: 0 });
  const view = await interviews.get(id);
  assert.equal(view.code, 'solution.hpp 1');
  assert.equal(view.rounds[1].given, true);
  await assert.rejects(interviews.next(id, { round: 0 }), { status: 409 }); // a double click
  await interviews.next(id, { round: 1 });
  assert.ok((await interviews.get(id)).finishedAt);
});

test('the clock ends the interview, and then everything is revealed', async () => {
  const { id } = await interviews.start('alerts');
  await assert.rejects(interviews.start('alerts'), { status: 409 });
  await interviews.answer(id, { round: 0, answer: 'A map' });
  clock += minutes(20);
  for (const late of [() => interviews.answer(id, { round: 0, answer: 'x' }), () => interviews.hint(id), () => interviews.next(id, { round: 0 }), () => interviews.judging(id)]) await assert.rejects(late, { status: 409 });
  const view = await interviews.get(id);
  assert.equal(view.finishedAt, 1000 + minutes(20));
  assert.equal(view.rounds[0].answer, 'A map');
  assert.deepEqual(view.rounds[0].points, ['Because']);
  assert.equal(view.unreached, 1);
  await interviews.start('alerts'); // no longer blocked
});

test('a submission counts if it was sent in time, even when judging ends later', async () => {
  const { id } = await interviews.start('alerts');
  const sent = clock;
  await interviews.finish(id);
  clock += minutes(1);
  assert.equal(submit(id, 0, 'accepted', 'mine', sent), true);
  assert.equal(submit(id, 0, 'accepted', 'mine', clock), false);
  assert.equal((await interviews.get(id)).solved, 1);
});

test('hints are given one at a time, and never run out of range', async () => {
  const { id } = await interviews.start('alerts');
  assert.deepEqual(await interviews.hint(id), { hints: ['one'], hintsLeft: 1 });
  await interviews.hint(id);
  assert.deepEqual(await interviews.hint(id), { hints: ['one', 'two'], hintsLeft: 0 });
});

test('a puzzle must say what to know first', async () => {
  const { interviews: list, issues } = await puzzles.list();
  assert.deepEqual(list.map((p) => [p.slug, p.know]), [['coins', [{ what: 'Arrays', lessons: ['arrays'] }]]]);
  assert.match(issues.join(), /puzzles\/vague.*"know"/);
});

test("the interviewer's answers to a puzzle stay hidden until the user asks", async () => {
  const { id } = await puzzles.start('coins');
  assert.equal((await puzzles.get(id)).rounds[0].clarify, null);
  assert.deepEqual(await puzzles.clarify(id), { clarify: [{ q: 'How many?', a: '1' }] });
  assert.equal((await puzzles.get(id)).rounds[0].clarify[0].a, '1');
  await puzzles.next(id, { round: 0 });
  assert.equal((await puzzles.get(id)).rounds[1].clarify, null);
});

test('a puzzle without a clock never runs out, and is kept apart from interviews', async () => {
  const { id } = await puzzles.start('coins', { timed: false });
  clock += minutes(100_000);
  const view = await puzzles.get(id);
  assert.deepEqual([view.finishedAt, view.deadline, view.minutes], [null, null, null]);
  await assert.rejects(puzzles.start('coins'), { status: 409 });
  await interviews.start('alerts');
  await puzzles.finish(id);
  assert.equal((await puzzles.get(id)).finishedAt, clock);
  assert.equal(data.interviews.length, 1);
});

test('Claude can read the code of a puzzle as it is typed, and its results wait for the end', async () => {
  const { id } = await puzzles.start('coins');
  assert.equal((await puzzles.code(id)).code, 'starter');
  clock += 1;
  await puzzles.draft(id, { round: 0, code: 'typing' });
  assert.deepEqual([(await puzzles.code(id)).code, (await puzzles.code(id)).minutesLeft], ['typing', 20]);
  clock += 1;
  puzzles.record(data, id, 0, { at: clock, code: 'sent', status: 'failed', passed: 1, total: 2, failing: [{ name: 'ties', message: 'wrong' }] });
  const seen = await puzzles.code(id);
  assert.deepEqual([seen.code, seen.failing[0].name], ['sent', 'ties']);
  await assert.rejects(puzzles.draft(id, { round: 1, code: 'x' }), { status: 409 });
  assert.match(await puzzles.script(id), /solution\.hpp 2/);
  assert.ok(!(await puzzles.prompt(id)).prompt.includes('solution.hpp 1'));
  assert.ok((await puzzles.prompt(id, { full: true })).prompt.includes('solution.hpp 1'));
  await assert.rejects(puzzles.results(id, { text: '{}' }), { status: 409 });
  await puzzles.finish(id);
  await assert.rejects(puzzles.results(id, { text: '{}' }), { status: 400 });
});
