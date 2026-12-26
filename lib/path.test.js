import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { createContent } from './content.js';
import { KINDS } from './mocks.js';
import { pathIssues, pathStages, placeInterviews } from './path.js';

const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const real = JSON.parse(fs.readFileSync(path.join(ROOT, 'learn', 'path.json'), 'utf8'));
const lesson = (slug, drills = []) => ({ slug, drills, problems: [] });
const stage = (id, lessons, drills = []) => ({ id, title: id, summary: '', lessons, first: { drills, problems: [] } });

test('the real path has every lesson once, after the lessons it needs', async () => {
  const all = (await createContent(ROOT).lessons()).tracks.flatMap((t) => t.lessons);
  assert.deepEqual(pathIssues(real, all), []);
});

test('problems to do first only need lessons that have come up', () => {
  const reached = new Set();
  for (const s of real.stages) {
    s.lessons.forEach((l) => reached.add(l));
    for (const p of s.first.problems) {
      const text = fs.readFileSync(path.join(ROOT, 'problems', p, 'description.md'), 'utf8').replaceAll('\r', '').split('\n## Task')[0];
      for (const [, l] of text.matchAll(/\/learn\/([\w-]+)/g)) assert.ok(reached.has(l), `${s.title}: ${p} needs ${l}`);
    }
  }
});

test('every interview has a place, after most of what it uses', () => {
  const dir = path.join(ROOT, 'interviews'), order = real.stages.flatMap((s) => s.lessons);
  const changing = fs.readdirSync(dir), puzzles = fs.readdirSync(path.join(ROOT, 'puzzles'));
  assert.deepEqual(real.interviews.map((i) => `${i.type}/${i.id}`).sort(),
    [...Object.keys(KINDS).map((k) => `mock/${k}`), ...changing.map((c) => `changing/${c}`), ...puzzles.map((p) => `puzzle/${p}`), 'stories/stories'].sort());
  const places = real.interviews.map((i) => order.indexOf(i.after));
  assert.ok(!places.includes(-1));
  assert.deepEqual(places, places.toSorted((a, b) => a - b));
  for (const { id, after } of real.interviews.filter((i) => i.type === 'changing')) {
    const uses = new Set(fs.readdirSync(path.join(dir, id)).filter((r) => /^\d+$/.test(r))
      .flatMap((r) => JSON.parse(fs.readFileSync(path.join(dir, id, r, 'meta.json'), 'utf8')).lessons));
    const covered = [...uses].filter((l) => order.indexOf(l) <= order.indexOf(after)).length;
    assert.ok(covered > uses.size / 2, `${id}: only ${covered} of ${uses.size} lessons come first`);
  }
});

test('a puzzle comes after every lesson that teaches what it needs', () => {
  const order = real.stages.flatMap((s) => s.lessons);
  // These come late. `know` itself explains the little that's needed from them: std::optional and std::span.
  const explained = ['expected-and-error-handling', 'ranges-and-views'];
  for (const { id, after } of real.interviews.filter((i) => i.type === 'puzzle')) {
    const { know } = JSON.parse(fs.readFileSync(path.join(ROOT, 'puzzles', id, 'meta.json'), 'utf8'));
    for (const l of know.flatMap((k) => k.lessons)) assert.ok(explained.includes(l) || order.indexOf(l) <= order.indexOf(after), `${id} comes before ${l}`);
  }
});

test('a puzzle counts only the lessons that it uses', () => {
  const lessons = ['a', 'b', 'c', 'd'].map((slug) => ({ slug, checksRight: slug === 'a' ? 1 : 0, checkCount: 1 }));
  const [p] = placeInterviews([{ type: 'puzzle', id: 'x', after: 'c' }], lessons, new Map([['puzzle/x', { title: 'X', uses: ['a', 'c', 'd', 'c'] }]]));
  assert.deepEqual(p, { type: 'puzzle', id: 'x', after: 'c', title: 'X', needs: ['a', 'c'], total: 2, left: 1 });
});

test('an interview counts the lessons before it that are left', () => {
  const lessons = [['a', 2, 2], ['b', 1, 3], ['c', 0, 3]].map(([slug, checksRight, checkCount]) => ({ slug, checksRight, checkCount }));
  const placed = placeInterviews([{ type: 'mock', id: 'x', after: 'a' }, { type: 'mock', id: 'y', after: 'b' }, { type: 'mock', id: 'gone', after: 'b' }],
    lessons, new Map([['mock/x', { title: 'X' }], ['mock/y', { title: 'Y' }]]));
  assert.deepEqual(placed.map((i) => [i.title, i.left, i.total]), [['X', 0, 1], ['Y', 1, 2]]);
});

test('mistakes in a path are found', () => {
  const all = [lesson('a', ['d']), lesson('b'), lesson('c')];
  assert.deepEqual(pathIssues({ stages: [stage('one', ['a', 'b']), stage('two', ['c'])], needs: { b: ['a'] } }, all), []);
  const bad = pathIssues({ stages: [stage('one', ['b', 'x'], ['d']), stage('two', ['a', 'a'])], needs: { b: ['a'] } }, all).join('; ');
  for (const m of ['no lesson called x', 'a is listed twice', 'c is missing', 'b comes before a', 'one: no lesson up to here has d']) assert.ok(bad.includes(m), m);
});

test('a lesson that the path leaves out is still shown', () => {
  const stages = pathStages({ stages: [stage('one', ['b'])], needs: {} }, [lesson('a'), lesson('b')]);
  assert.deepEqual(stages.map((s) => s.lessons.map((l) => l.slug)), [['b'], ['a']]);
});
