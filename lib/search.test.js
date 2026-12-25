import assert from 'node:assert/strict';
import path from 'node:path';
import test from 'node:test';
import { createContent } from './content.js';
import { search } from './search.js';

const content = createContent(path.join(import.meta.dirname, '..'));
const [learn, drills, problems, exercises, stages] = await Promise.all([content.lessons(), content.drills(), content.problems(), content.exercises(), content.stages()]);
const site = { lessons: learn.tracks.flatMap((t) => t.lessons), drills: drills.list, problems: problems.list, exercises: exercises.list, stages: stages.list };
const find = (q, more) => search(q, { ...site, ...more });

test('the obvious result comes first', () => {
  for (const [q, href] of [['smart pointers', '/learn/smart-pointers'], ['lru', '/problems/lru-cache'], ['order book', '/learn/order-book-design'], ['limit order book', '/problems/order-book'], ['Cache coherency', '/learn/cache-coherency'], ['roadmap', '/roadmap'], ['mock interviews', '/mock'], ['scope guard', '/drills/scope-guard']]) {
    assert.ok(find(q).slice(0, 2).some((r) => r.href === href), `${q}: ${find(q).slice(0, 3).map((r) => r.href)}`);
  }
});

test('words inside a lesson are found, with the line they are on', () => {
  const r = find('mesi').find((x) => x.type === 'Lesson');
  assert.match(`${r.heading} ${r.detail}`, /mesi/i);
  assert.ok(find('false-sharing').some((x) => x.href === '/learn/cache-coherency'));
  assert.ok(find('std::move').length && find('c++').length);
});

test('every word has to match, and odd input is safe', () => {
  assert.deepEqual(find('smart zzzz'), []);
  for (const q of ['', '   ', '.*', '((', '\\', 'a'.repeat(200), '- - -', '__proto__']) assert.ok(Array.isArray(find(q)));
  assert.ok(find('a').length <= 30);
});

test('notes are found by what they say', () => {
  const [r] = find('zebra crossing', { notes: { templates: { text: 'First line\nRemember the zebra crossing trick' }, 'not-a-lesson': { text: 'zebra crossing' } } });
  assert.deepEqual([r.type, r.href, r.detail], ['Your notes', '/learn/templates', 'Remember the zebra crossing trick']);
});

test('a real interview is found by its firm, its date and its questions', () => {
  const realInterviews = [{ id: 7, date: '2026-01-31', firm: 'Zebra Capital', round: 'Final', notes: '', questions: [{ text: 'How does a mutex work?', result: 'badly', note: 'I forgot the futex', lessons: [] }] }];
  for (const q of ['zebra', 'zebra january', 'mutex work', 'forgot futex']) {
    const r = find(q, { realInterviews }).find((x) => x.type === 'Real interview');
    assert.deepEqual([r?.title, r?.href], ['Zebra Capital: Final', '/interviews#interview-7'], q);
  }
  assert.equal(find('mutex work', { realInterviews }).find((x) => x.type === 'Real interview').detail, 'How does a mutex work?');
});
