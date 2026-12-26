import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { after, test } from 'node:test';
import { fileURLToPath } from 'node:url';
import { createContent } from './content.js';
import { createTools } from './mcp.js';

const root = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'daemon-mcp-'));
after(() => fs.rmSync(dir, { recursive: true, force: true }));
const file = path.join(dir, 'progress.json');
const HOUR = 3_600_000, now = Date.now();
const GARBAGE = /undefined(?!-behaviour)|NaN|\[object/; // there's a lesson called undefined-behaviour

const content = createContent(root);
const lessons = (await content.lessons()).stages.flatMap((s) => s.lessons);
const question = (await content.questions()).list[0];
const right = question.options.findIndex((o) => o.correct);
const lesson = lessons.find((l) => l.checks.filter((c) => c.options).length >= 2);
const [answered, unanswered] = lesson.checks.filter((c) => c.options);
const reference = async (kind, slug) => (await (await content[kind](slug)).solution()).trim();
const sent = (code, status) => ({
  id: 1, at: now - HOUR, code, status, passed: status === 'accepted' ? 2 : 1, total: 2,
  result: { status, tests: [{ name: 'the first test', status: 'pass', message: '' }, { name: 'the hard test', status: status === 'accepted' ? 'pass' : 'wrong', message: 'expected 3, got 4' }] },
});
const mock = (extra) => ({ id: 1, kind: 'maths', startedAt: now - 9 * HOUR, minutes: 30, items: [{ type: 'question', id: question.id, answer: right }], ...extra });
const progress = (extra) => ({
  version: 1, mcq: { [question.id]: { attempts: [{ at: now - HOUR, choice: (right + 1) % 4, correct: false }] } },
  checks: { [answered.id]: { attempts: [{ at: now - HOUR, answer: 0, correct: answered.options[0].correct === true }] } },
  drills: { 'scope-guard': { lastAt: now - HOUR, submissions: [sent('// MY SOLVED CODE', 'accepted')] } },
  problems: { 'raii-fd': { lastAt: now, submissions: [sent('// MY FAILING CODE', 'failed')], draft: { code: '// MY DRAFT', at: now } } },
  stories: { list: [{ id: 1, title: 'The slow parser', situation: 'S1', action: 'A1', result: 'R1', lesson: 'L1', themes: [], updatedAt: now }], practice: [] },
  realInterviews: [
    { id: 1, date: '2026-01-05', firm: 'First Firm', round: 'Phone screen', notes: 'MY OVERALL NOTE', questions: [{ text: 'What is RAII?', result: 'badly', note: 'MY QUESTION NOTE', lessons: ['object-lifetime', 'gone'] }] },
    { id: 2, date: '2026-02-05', firm: 'Second Firm', round: 'Final', notes: '', questions: [{ text: 'Any hobbies?', result: 'well', note: '', lessons: [] }] },
  ],
  mocks: [mock()], ...extra,
});
async function call(name, args = {}, data = progress()) {
  fs.writeFileSync(file, typeof data === 'string' ? data : JSON.stringify(data));
  const before = fs.readFileSync(file, 'utf8');
  try {
    return await createTools({ root, dataDir: dir }).find((t) => t.name === name).run(args);
  } finally {
    assert.deepEqual(fs.readdirSync(dir), ['progress.json'], `${name} left another file`);
    assert.equal(fs.readFileSync(file, 'utf8'), before, `${name} changed the saved progress`);
  }
}

test('progress shows what is done, started and next', async () => {
  const text = await call('study_progress');
  assert.match(text, /Drills \| 1 of \d+/);
  assert.match(text, /raii-fd \| 1 of 2 tests passed/);
  assert.match(text, /Next lesson:\*\* Interview technique/);
  assert.ok(!GARBAGE.test(text));
});

test('material can be searched, and shows its status', async () => {
  assert.match(await call('find_material', { kind: 'drills', status: 'done' }), /^1 found.*\n[\s\S]*scope-guard/);
  assert.match(await call('find_material', { kind: 'problems', status: 'started' }), /^1 found.*\n[\s\S]*raii-fd/);
  assert.match(await call('find_material', { kind: 'lessons', search: 'cache', limit: 1 }), /the first 1 shown/);
  assert.match(await call('find_material', { kind: 'lessons', search: 'no-such-word' }), /^0 found/);
});

test('an unsolved exercise comes with their code and the failing tests, but not the solution', async () => {
  const text = await call('read_exercise', { kind: 'problems', slug: 'raii-fd' });
  for (const part of ['MY FAILING CODE', 'MY DRAFT', 'the hard test', 'expected 3, got 4']) assert.ok(text.includes(part), part);
  assert.ok(!text.includes(await reference('problem', 'raii-fd')));
  assert.ok(!text.includes('## Editorial'));
  const solved = await call('read_exercise', { kind: 'drills', slug: 'scope-guard' });
  assert.ok(solved.includes('MY SOLVED CODE') && solved.includes(await reference('drill', 'scope-guard')));
});

test('every kind of exercise can be read before it is started', async () => {
  for (const [kind, list] of [['drills', 'drills'], ['problems', 'problems'], ['debugging', 'exercises'], ['project', 'stages']]) {
    const [first] = (await content[list]()).list;
    assert.match(await call('read_exercise', { kind, slug: first.slug }, progress({ drills: {}, problems: {} })), /The code they start from/);
  }
  await assert.rejects(call('read_exercise', { kind: 'drills', slug: '../problems/raii-fd' }), /nothing called/);
});

test('a real problem in a debugging exercise is kept back until the notes are compared', async () => {
  const [{ slug }] = (await content.exercises()).list;
  const findings = await (await content.exercise(slug)).findings();
  const notes = (compared) => progress({ debugging: { [slug]: { submissions: [], notes: { list: [{ line: 1, text: 'MY NOTE' }], compared } } } });
  const hidden = await call('read_exercise', { kind: 'debugging', slug }, notes(false));
  assert.ok(hidden.includes('MY NOTE') && !hidden.includes(findings[0].why));
  assert.ok((await call('read_exercise', { kind: 'debugging', slug }, notes(true))).includes(findings[0].why));
});

test('a lesson gives the answers only to checks that have been answered', async () => {
  const text = await call('read_lesson', { slug: lesson.slug });
  assert.ok(text.includes(answered.explanation) && text.includes(unanswered.question));
  assert.ok(!text.includes(unanswered.explanation));
  assert.ok(!text.includes(`- ${unanswered.options.find((o) => o.correct).text} (right)`));
});

test('wrong answers show what was chosen and what was right', async () => {
  const text = await call('wrong_answers', {}, progress({ mocks: [] }));
  assert.ok(text.includes(`- ${question.options[right].text} (right)`) && text.includes(`- ${question.options[(right + 1) % 4].text} (their answer)`));
  assert.ok(text.includes(question.explanation));
});

test('an interview that ran out of time is marked, without saving that', async () => {
  assert.match(await call('interview_results'), /mock \| 1 \| Probability \|.*\| 1 of 1 questions right/);
  assert.match(await call('interview_results', { type: 'mock', id: 1 }), /\[Right\]/);
  await assert.rejects(call('interview_results', { type: 'mock', id: 7 }), /No such interview/);
});

test('an interview that changes can be gone over once it is finished', async () => {
  const round = { startedAt: now - 3 * HOUR, endedAt: now - 2 * HOUR, answer: 'MY REASON', hints: 0, submissions: [], code: '// MY ALERTS', solved: true, given: false };
  const done = { id: 1, slug: 'price-alerts', startedAt: now - 3 * HOUR, minutes: 57, finishedAt: now - 2 * HOUR, rounds: [round] };
  const text = await call('interview_results', { type: 'changing', id: 1 }, progress({ interviews: [done] }));
  assert.ok(text.includes('MY REASON') && text.includes('MY ALERTS'));
});

test('nothing that could help is given out during a timed interview', async () => {
  for (const active of [progress({ mocks: [mock({ startedAt: now })] }),
    progress({ interviews: [{ id: 1, slug: 'price-alerts', startedAt: now, minutes: 57, rounds: [{ startedAt: now, answer: '', hints: 0, submissions: [], solved: false }] }] })]) {
    for (const [name, args] of [['read_lesson', { slug: lesson.slug }], ['read_exercise', { kind: 'drills', slug: 'scope-guard' }], ['wrong_answers', {}], ['interview_results', { type: 'mock', id: 1 }]]) {
      await assert.rejects(call(name, args, active), /in a timed interview/, name);
    }
    assert.match(await call('study_progress', {}, active), /In a timed interview now/);
  }
});

test('stories are given in full', async () => {
  const text = await call('behavioural_stories');
  for (const part of ['The slow parser', 'S1', 'A1', 'R1', 'L1']) assert.ok(text.includes(part));
});

test('real interviews are given newest first, with their questions and lessons', async () => {
  const text = await call('real_interviews');
  for (const part of ['First Firm: Phone screen, 2026-01-05', 'MY OVERALL NOTE', 'What is RAII?', 'It went badly. Their note: MY QUESTION NOTE', '(`object-lifetime`)', 'Any hobbies?']) assert.ok(text.includes(part), part);
  assert.ok(text.indexOf('Second Firm') < text.indexOf('First Firm'));
  assert.match(text, /\| object-lifetime \| 1 \| 0 \| 0 \| 1 \|/);
  assert.ok(!text.includes('gone') && !GARBAGE.test(text));
});

test('the study plan has each day until the interview', async () => {
  const at = (n) => { const d = new Date(now); d.setDate(d.getDate() + n); return `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, '0')}-${String(d.getDate()).padStart(2, '0')}`; };
  const text = await call('study_plan', {}, progress({ plan: { date: at(10), hours: 2 } }));
  assert.match(text, /in 10 days[^]*## Today[^]*- lesson: [^]*Nothing new\.[^]*No time for/);
  assert.ok(!GARBAGE.test(text), text.match(GARBAGE)?.[0]);
  assert.match(await call('study_plan', {}, progress({ plan: { date: at(0), hours: 2 } })), /is today/);
  assert.match(await call('study_plan', {}, progress({ plan: { date: at(-3), hours: 2 } })), /was on/);
  assert.match(await call('study_plan'), /haven't set an interview date/);
});

test('with no progress every tool still works, and a damaged file is left alone', async () => {
  const empty = { version: 1, problems: {}, mcq: {} };
  for (const [name, args] of [['study_progress'], ['find_material', { kind: 'project' }], ['wrong_answers'], ['interview_results'], ['behavioural_stories'], ['real_interviews']]) {
    assert.ok(!GARBAGE.test(await call(name, args, empty)), name);
  }
  assert.match(await call('read_lesson', { slug: lesson.slug }, empty), /Not answered yet/);
  await assert.rejects(call('study_progress', {}, '{"version": 1, "prob'), /couldn't be read/);
  await assert.rejects(call('study_progress', {}, '[]'), /damaged/);
});

test('Claude can start the server, and every tool says that it only reads', { timeout: 30_000 }, async () => {
  fs.writeFileSync(file, JSON.stringify(progress()));
  const p = spawn(process.execPath, [path.join(root, 'scripts', 'mcp.js')], { env: { ...process.env, DATA_DIR: dir }, cwd: os.tmpdir(), stdio: ['pipe', 'pipe', 'inherit'] });
  const waiting = new Map();
  let text = '';
  p.stdout.on('data', (d) => {
    text += d;
    const lines = text.split('\n');
    text = lines.pop();
    for (const m of lines.map((l) => JSON.parse(l))) waiting.get(m.id)?.(m.result);
  });
  const send = (id, method, params) => new Promise((resolve) => { waiting.set(id, resolve); p.stdin.write(`${JSON.stringify({ jsonrpc: '2.0', id, method, params })}\n`); });
  try {
    assert.equal((await send(1, 'initialize', { protocolVersion: '2025-06-18', capabilities: {}, clientInfo: { name: 'test', version: '1' } })).serverInfo.name, 'daemon');
    const { tools } = await send(2, 'tools/list', {});
    assert.equal(tools.length, 11);
    assert.ok(tools.every((t) => t.annotations.readOnlyHint === true && t.description));
    assert.match((await send(3, 'tools/call', { name: 'study_progress', arguments: {} })).content[0].text, /# Progress on/);
    const bad = await send(4, 'tools/call', { name: 'read_lesson', arguments: { slug: 'nope' } });
    assert.ok(bad.isError && /no lesson called/.test(bad.content[0].text));
  } finally {
    p.stdin.end();
  }
  assert.equal(await new Promise((resolve) => { p.on('exit', resolve); }), 0); // it stops when Claude does
});
