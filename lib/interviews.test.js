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
write('broken/meta.json', { title: 'Broken', summary: 'Has no rounds' });

let clock, data, interviews;
beforeEach(() => {
  clock = 1000;
  data = {};
  const store = { read: () => structuredClone(data), update: (fn) => { const copy = structuredClone(data); const result = fn(copy); data = copy; return result; } };
  interviews = createInterviews({ dir: root, store, now: () => clock, fail: (status, message) => { throw Object.assign(new Error(message), { status }); } });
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
