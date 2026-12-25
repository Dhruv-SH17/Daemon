import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { createStore } from './store.js';
import { createStories, nextQuestion, questionsIssue, speakingSeconds } from './stories.js';

const FILE = new URL('../behavioural/questions.json', import.meta.url);
const real = JSON.parse(fs.readFileSync(FILE, 'utf8'));
const text = { title: 'A late feed', situation: 'It was late.', action: 'I fixed it.', result: 'It was on time.', lesson: '', themes: [] };

function setup() {
  const store = createStore(fs.mkdtempSync(path.join(os.tmpdir(), 'daemon-stories-')));
  const fail = (status, message) => { throw Object.assign(new Error(message), { status }); };
  return { store, stories: createStories({ file: FILE, store, fail }) };
}
const status = (code) => (e) => e.status === code;

test('the question file is sound, and every theme has questions', () => {
  assert.equal(questionsIssue(real), null);
  for (const t of real.themes) assert.ok(real.questions.some((q) => q.theme === t.id), t.id);
  assert.ok(!JSON.stringify(real).includes('—'));
  assert.match(questionsIssue({ ...real, questions: [...real.questions, real.questions[0]] }), /repeated id/);
});

test('speaking time follows the number of words', () => {
  const words = (n) => Array(n).fill('word').join(' ');
  assert.equal(speakingSeconds({ situation: words(70), action: words(140), result: words(70), lesson: '' }), 120);
});

test('the next question is new, then badly rated, then old', () => {
  const qs = ['a', 'b', 'c'].map((id) => ({ id }));
  const p = (question, rating, at) => ({ question, rating, at });
  assert.equal(nextQuestion(qs, []).id, 'a');
  assert.equal(nextQuestion(qs, [], 'a').id, 'b');
  assert.equal(nextQuestion(qs, [p('a', 1, 1), p('b', 3, 2)]).id, 'c');
  assert.equal(nextQuestion(qs, [p('a', 3, 1), p('b', 1, 2), p('c', 2, 3)]).id, 'b');
  assert.equal(nextQuestion(qs, [p('b', 3, 1), p('a', 3, 2), p('c', 3, 3)]).id, 'b');
});

test('stories are saved, changed and deleted', async () => {
  const { stories } = setup();
  const made = await stories.create({ ...text, themes: [real.themes[0].id] });
  const changed = await stories.update(made.id, { ...text, title: 'New', base: made.updatedAt });
  await assert.rejects(stories.update(made.id, { ...text, base: made.updatedAt }), status(409));
  assert.equal((await stories.list()).stories[0].title, 'New');
  assert.ok(changed.updatedAt > made.updatedAt);
  stories.remove(made.id);
  assert.deepEqual((await stories.list()).stories, []);
  assert.throws(() => stories.remove(made.id), status(404));
  assert.notEqual((await stories.create(text)).id, made.id); // ids aren't used again, since practice refers to them
});

test('bad stories and practice are refused', async () => {
  const { stories } = setup();
  await assert.rejects(stories.create({ ...text, title: ' ' }), status(400));
  await assert.rejects(stories.create({ ...text, action: 'x'.repeat(6001) }), status(400));
  await assert.rejects(stories.create({ ...text, themes: ['nope'] }), status(400));
  const good = { question: real.questions[0].id, seconds: 90, rating: 2 };
  await assert.rejects(stories.practise({ ...good, rating: 4 }), status(400));
  await assert.rejects(stories.practise({ ...good, story: 9 }), status(404));
  await stories.practise(good);
  const { practice, next } = await stories.list();
  assert.equal(practice.length, 1);
  assert.notEqual(next, good.question);
});

test('resetting progress keeps the stories', async () => {
  const { store, stories } = setup();
  await stories.create(text);
  store.update((data) => { data.problems.x = { submissions: [] }; });
  store.reset();
  assert.deepEqual(store.read().problems, {});
  assert.equal((await stories.list()).stories.length, 1);
});
