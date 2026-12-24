import assert from 'node:assert/strict';
import test from 'node:test';
import { overview } from './overview.js';

const now = new Date(2026, 5, 10, 12).getTime(), day = 86_400_000;
const item = (slug, estimatedMinutes) => ({ slug, title: `T-${slug}`, estimatedMinutes, difficulty: 'easy', topics: ['os'], summary: '' });
const lesson = (slug, drills) => ({ slug, title: `L-${slug}`, summary: '', minutes: 10, drills, problems: ['p1'], questions: [], checks: [{ id: `${slug}-1`, question: 'SECRET' }] });
const site = {
  tracks: [{ id: 't', title: 'Track', summary: 'S', lessons: [lesson('a', ['d1', 'd2']), lesson('b', ['d2'])] }],
  drills: [item('d1', 5), item('d2', 20)], problems: [item('p1', 45)], exercises: [], stages: [item('s1', 60)],
  questions: ['q1', 'q2', 'q3', 'q4'].map((id) => ({ id, topic: 'cpu', question: 'SECRET' })), now,
};

test('with no progress, everything is left, and a drill in two lessons counts once', () => {
  const text = overview({ ...site, data: {} });
  // Reading 20, two checks at 2.5, drills 25
  assert.match(text, /Lessons, with their checks and drills \| 0 of 2 \| 50 min \| 50 min/);
  assert.match(text, /Coding problems \| 0 of 1 \| 45 min \| 45 min/);
  assert.match(text, /Total time left: about 2\.7 h/); // 50 + 45 + 6 + 60 = 161 minutes
  assert.match(text, /no questions have been answered/);
  assert.ok(!text.includes('SECRET') && !/undefined|NaN/.test(text));
});

test('progress, weak topics and reviews are counted, and code is left out', () => {
  const wrong = { attempts: [{ at: now - 2 * day, correct: false }] };
  const text = overview({ ...site, data: {
    checks: { 'a-1': { attempts: [{ at: now, correct: true }] } },
    drills: { d1: { submissions: [{ status: 'accepted', at: now - 8 * day, code: 'MYCODE' }] }, d2: { submissions: [{ status: 'accepted', at: now }] } },
    problems: { p1: { submissions: [{ status: 'failed', at: now, code: 'MYCODE' }] } }, mcq: { q1: wrong, q2: wrong, q3: wrong },
  } });
  assert.match(text, /Lessons, with their checks and drills \| 1 of 2 \| 50 min \| 3 min/); // one check: lesson b was started by its drill
  assert.match(text, /T-p1 \| 45 \| easy \| os \| attempted/);
  assert.match(text, /cpu \(0% right recently\)/);
  assert.match(text, /Reviews due today:\*\* 3 questions and 1 drills/);
  assert.ok(!text.includes('MYCODE'));
});
