import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { createStore } from './store.js';

const solved = { submissions: [{ status: 'accepted' }] };
function setUp(t) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'daemon-store-'));
  t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
  let day = 1;
  const store = createStore(dir, { now: () => new Date(2026, 0, day, 12).getTime() });
  const copies = () => (fs.existsSync(path.join(dir, 'backups')) ? fs.readdirSync(path.join(dir, 'backups')).sort() : []);
  return { dir, store, copies, on: (d) => { day = d; }, name: (d) => `progress-2026-01-${String(d).padStart(2, '0')}.json` };
}

test('one copy is kept for each day of the last week, and finished work is never dropped', (t) => {
  const { store, copies, on, name } = setUp(t);
  store.update((d) => { d.problems.first = solved; });
  assert.deepEqual(copies(), []); // there was nothing to copy yet
  for (let d = 2; d <= 12; d++) {
    on(d);
    for (let i = 0; i < 3; i++) store.update((data) => { data.problems[`p${d}`] = solved; });
  }
  assert.deepEqual(copies(), [6, 7, 8, 9, 10, 11, 12].map(name));
  assert.equal(Object.keys(store.read().problems).length, 12);
});

test('an old copy stays while it has finished work that is nowhere else', (t) => {
  const { store, copies, on, name } = setUp(t);
  store.update((d) => { d.problems.lost = solved; });
  on(2);
  store.update((d) => { d.problems = {}; }); // the copy from the 2nd is now the only one with it
  on(3);
  store.update((d) => { d.mcq.q = { attempts: [] }; });
  on(20);
  store.update((d) => { d.problems.other = solved; });
  assert.deepEqual(copies(), [2, 20].map(name));
});

test('a damaged file is replaced by the newest good copy, and kept', (t) => {
  const { dir, store, on, name } = setUp(t);
  store.update((d) => { d.problems.a = solved; });
  on(2);
  store.update((d) => { d.problems.b = solved; });
  fs.writeFileSync(path.join(dir, 'backups', name(3)), 'broken too');
  fs.writeFileSync(path.join(dir, 'progress.json'), '{"version":1,');
  const data = store.read();
  assert.deepEqual(Object.keys(data.problems), ['a']);
  assert.match(data.notice, /copy from 2 January/);
  assert.equal(fs.readdirSync(dir).filter((f) => f.startsWith('progress.damaged-')).length, 1);
  assert.deepEqual(Object.keys(store.read().problems), ['a']);
});

test('a backup that fails does not stop progress being saved', (t) => {
  const { dir, store, on } = setUp(t);
  store.update((d) => { d.problems.a = solved; });
  fs.writeFileSync(path.join(dir, 'backups'), 'a file where the folder should be');
  on(2);
  t.mock.method(console, 'error', () => {});
  store.update((d) => { d.problems.b = solved; });
  assert.deepEqual(Object.keys(store.read().problems), ['a', 'b']);
});

test('resetting keeps stories, notes, real interviews, review timers and the interview date', (t) => {
  const { store } = setUp(t);
  const kept = { stories: { list: [1] }, notes: { x: { text: 'n' } }, plan: { date: '2026-02-01', hours: 2 }, realInterviews: [{ id: 1 }], customReviews: [{ id: 2 }] };
  store.update((d) => Object.assign(d, { problems: { a: solved }, ...kept }));
  store.reset();
  assert.deepEqual(store.read(), { version: 1, problems: {}, mcq: {}, ...kept });
});
