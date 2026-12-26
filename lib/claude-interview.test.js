import assert from 'node:assert/strict';
import { test } from 'node:test';
import { FORMAT, interviewerPrompt, readResults, SCORES, verdict } from './claude-interview.js';

const at = { slug: 'candles', id: 3, parts: 3 };
const result = (extra = {}, score = 3) => ({
  format: FORMAT, puzzle: 'candles', attempt: 3, scores: Object.fromEntries(Object.keys(SCORES).map((k) => [k, { score, why: 'Because' }])),
  parts: [{ part: 1, outcome: 'solved', hints: 0, notes: 'Fine' }], strengths: ['Asked first'], improve: [], study: [], summary: 'Good', ...extra,
});
const read = (value) => readResults(typeof value === 'string' ? value : JSON.stringify(value), at);

test('the example in the prompt can be read back', () => {
  const prompt = interviewerPrompt({ slug: 'candles', title: 'Candles', id: 3, minutes: 45, aim: 45 });
  const example = prompt.match(/```json\n([^]*?)\n```/)[1];
  assert.equal(read(example).parts.length, 3);
  assert.ok(!prompt.includes('# Your script') && prompt.includes('puzzle_code'));
  const full = interviewerPrompt({ slug: 'candles', title: 'Candles', id: 3, minutes: null, aim: 45, secret: 'THE SCRIPT' });
  assert.ok(full.includes('THE SCRIPT') && !full.includes('puzzle_code') && !/null|undefined/.test(full));
});

test('results are found among other words, and with curly quotes', () => {
  assert.equal(read(`Here you go:\n\`\`\`json\n${JSON.stringify(result(), null, 2)}\n\`\`\`\nThanks!`).summary, 'Good');
  assert.equal(read(JSON.stringify(result()).replace(/"([^"]*)"/g, '\u201c$1\u201d')).summary, 'Good');
});

test('results that are broken, or for something else, are refused with a reason', () => {
  assert.throws(() => read('It went well'), /couldn't be read/);
  assert.throws(() => read(''), /Paste/);
  assert.throws(() => read({ hello: 1 }), /aren't interview results/);
  assert.throws(() => read(result({ attempt: 4 })), /another attempt/);
  assert.throws(() => read(result({}, 5)), /1 to 4/);
  assert.throws(() => read(result({ scores: {} })), /"clarifying" is missing/);
  const odd = read(result({ parts: 'none', strengths: [1, 'x'.repeat(9999)], summary: { a: 1 } }));
  assert.deepEqual([odd.parts.length, odd.parts[0].outcome, odd.strengths.length, odd.summary], [3, 'not_reached', 1, '']);
});

test("a pass needs good scores and the site's own tests", () => {
  assert.equal(verdict(read(result()), [true, true]).passed, true);
  const unsolved = verdict(read(result({}, 4)), [true, false, false]);
  assert.equal(unsolved.passed, false);
  assert.match(unsolved.reasons.join(), /part 2/);
  assert.equal(verdict(read(result({}, 4)), [true]).passed, false); // never reached part 2
  assert.match(verdict(read(result({}, 2)), [true, true]).reasons.join(), /2\.0/);
  const one = result({}, 4);
  one.scores.coding.score = 1;
  assert.match(verdict(read(one), [true, true]).reasons.join(), /Code scored 1/);
});
