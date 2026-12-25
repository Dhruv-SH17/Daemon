import assert from 'node:assert/strict';
import { test } from 'node:test';
import { lessonProgress } from './progress.js';

const lesson = { checks: [{ id: 'a' }, { id: 'b' }], drills: ['d'], problems: ['p'] };
const answered = (...correct) => ({ attempts: correct.map((c) => ({ correct: c })) });
const solved = { submissions: [{ status: 'failed' }, { status: 'accepted' }] };

test('a lesson is done without its full problems', () => {
  const data = { checks: { a: answered(true), b: answered(false, true) }, drills: { d: solved }, problems: {} };
  assert.equal(lessonProgress(lesson, data).status, 'done');
});

test('a lesson needs every check right and every drill solved', () => {
  const checks = { a: answered(true), b: answered(true) };
  assert.equal(lessonProgress(lesson, { checks, drills: {}, problems: { p: solved } }).status, 'started');
  assert.equal(lessonProgress(lesson, { checks: { a: answered(true), b: answered(false) }, drills: { d: solved } }).status, 'started');
  assert.equal(lessonProgress(lesson, {}).status, 'new');
});
