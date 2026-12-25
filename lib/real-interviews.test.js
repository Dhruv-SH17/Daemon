import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { createContent } from './content.js';
import { cameUp, createRealInterviews } from './real-interviews.js';
import { createStore } from './store.js';

const content = createContent(path.join(import.meta.dirname, '..'));
const question = (extra) => ({ text: 'What is RAII?', result: 'partly', note: '', lessons: ['object-lifetime'], ...extra });
const entry = (extra) => ({ date: '2026-01-31', firm: 'A Firm', round: 'Phone screen', notes: '', questions: [question()], ...extra });

function setup(t) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'daemon-real-'));
  t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
  const store = createStore(dir);
  const fail = (status, message) => { throw Object.assign(new Error(message), { status }); };
  return { store, log: createRealInterviews({ content, store, fail }) };
}
const status = (code) => (e) => e.status === code;

test('what came up is counted for each lesson, and once for each question', () => {
  const data = { realInterviews: [
    entry({ questions: [question({ lessons: ['a', 'b', 'a'] }), question({ result: 'badly', lessons: ['a'] })] }),
    entry({ questions: [question({ result: 'well', lessons: ['a', 'no-longer-a-lesson'] }), question({ lessons: [] })] }), entry({ questions: [] })] };
  assert.deepEqual([...cameUp(data)], [
    ['a', { times: 3, badly: 1, partly: 1, well: 1 }], ['b', { times: 1, badly: 0, partly: 1, well: 0 }], ['no-longer-a-lesson', { times: 1, badly: 0, partly: 0, well: 1 }]]);
  assert.equal(cameUp({}).size, 0);
});

test('interviews are saved, changed and deleted, and listed newest first', async (t) => {
  const { log } = setup(t);
  assert.deepEqual((await log.list()).interviews, []);
  const old = await log.create(entry({ firm: ' Old ', date: '2025-12-01' }));
  const made = await log.create(entry({ questions: [question(), question({ text: 'Any hobbies?', result: 'well', lessons: [] })] }));
  const same = await log.create(entry({ firm: 'Same day', questions: [] }));
  assert.equal(old.firm, 'Old');
  assert.deepEqual((await log.list()).interviews.map((i) => i.id), [same.id, made.id, old.id]);
  const changed = await log.update(String(old.id), { ...entry({ firm: 'New' }), base: structuredClone(old) });
  assert.deepEqual([changed.id, changed.firm], [old.id, 'New']);
  await assert.rejects(log.update(String(old.id), { ...entry(), base: old }), status(409)); // changed in another tab
  log.remove(String(same.id));
  assert.equal((await log.list()).interviews.length, 2);
  assert.throws(() => log.remove(String(same.id)), status(404));
  await assert.rejects(log.update('99', { ...entry(), base: old }), status(404));
});

test('a lesson that no longer exists is left out of the summary, and the interview is still listed', async (t) => {
  const { store, log } = setup(t);
  store.update((data) => { data.realInterviews = [{ id: 1, ...entry({ questions: [question({ lessons: ['gone', 'object-lifetime'] })] }) }]; });
  const { interviews, topics } = await log.list();
  assert.equal(interviews.length, 1);
  assert.deepEqual(topics.map((x) => [x.slug, x.times]), [['object-lifetime', 1]]);
});

test('bad entries are refused, and nothing is saved', async (t) => {
  const { store, log } = setup(t);
  const tomorrow = new Date(Date.now() + 36 * 3_600_000).toISOString().slice(0, 10);
  const bad = [{ date: '2026-02-30' }, { date: '31/01/2026' }, { date: '1826-01-31' }, { date: 5 }, { date: tomorrow }, { firm: ' ' }, { firm: 'x'.repeat(101) }, { round: '' }, { notes: 5 }, { notes: 'x'.repeat(5001) },
    { questions: 'none' }, { questions: [null] }, { questions: Array(41).fill(question()) }];
  const badQuestions = [{ text: '' }, { text: 'x'.repeat(2001) }, { result: 'fine' }, { result: undefined }, { note: 'x'.repeat(1001) }, { lessons: ['no-such-lesson'] }, { lessons: 'cpp' }, { lessons: undefined }];
  for (const b of [...bad, ...badQuestions.map((q) => ({ questions: [question(q)] }))]) await assert.rejects(log.create(entry(b)), status(400), JSON.stringify(b).slice(0, 80));
  assert.equal(store.read().realInterviews, undefined);
});

test('lessons are suggested from the words of a question', async (t) => {
  const { log } = setup(t);
  for (const [text, slug] of [["What's the difference between unique_ptr and shared_ptr?", 'smart-pointers'], ['What is false sharing and how do you fix it?', 'cache-coherency'],
    ['Reverse a linked list', 'linked-lists-and-trees'], ['Design a limit order book', 'order-book-design'], ['Tell me about a time you disagreed with a colleague', 'behavioural-interviews'],
    ['You roll a die until you get a 6. How many rolls do you expect?', 'expected-value'], ['What is a TLB miss?', 'virtual-memory-hardware']]) {
    const { lessons } = await log.suggest({ text });
    assert.equal(lessons[0], slug, text);
    assert.ok(lessons.length <= 3);
  }
  for (const text of ['', '?!', 'What is it?', '.*((', '__proto__ constructor']) assert.ok(Array.isArray((await log.suggest({ text })).lessons));
  assert.deepEqual((await log.suggest({ text: 'What is it?' })).lessons, []);
  await assert.rejects(log.suggest({}), status(400));
  await assert.rejects(log.suggest({ text: 'x'.repeat(2001) }), status(400));
});
