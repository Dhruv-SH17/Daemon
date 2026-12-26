// Checks content. Usage: node scripts/validate.js [problem, drill, debugging exercise, project stage, interview, puzzle or lesson slug | track id | mcq-file.json]...
// A lesson slug also checks its drills, and a track id checks all its lessons. With no arguments, checks everything.
// For each problem: the reference solution must be accepted without warnings, the starter must compile
// but not pass, and every file in wrong/ must compile (or be rejected) and not pass.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { runJudge } from '../judge/index.js';
import { findingsIssue } from '../lib/findings.js';
import { loadInterview } from '../lib/interviews.js';
import { asMap, stageFiles } from '../lib/project.js';

const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const PROBLEMS = path.join(ROOT, 'problems');
const DRILLS = path.join(ROOT, 'drills');
const DEBUGGING = path.join(ROOT, 'debugging');
const PROJECT = path.join(ROOT, 'project');
const INTERVIEWS = path.join(ROOT, 'interviews');
const PUZZLES = path.join(ROOT, 'puzzles');
const LEARN = path.join(ROOT, 'learn');
const MCQ = path.join(ROOT, 'mcq');
const args = process.argv.slice(2);
const folders = (dir) => (fs.existsSync(dir) ? fs.readdirSync(dir, { withFileTypes: true }).filter((e) => e.isDirectory()).map((e) => e.name) : []);
const json = (...p) => JSON.parse(fs.readFileSync(path.join(...p), 'utf8'));
const tracks = json(LEARN, 'tracks.json');
const names = args.filter((a) => !a.endsWith('.json')).flatMap((a) => tracks.find((t) => t.id === a)?.lessons ?? [a]);
const lessonSlugs = args.length ? names.filter((a) => folders(LEARN).includes(a)) : tracks.flatMap((t) => t.lessons);
const lessonDrills = lessonSlugs.flatMap((s) => { try { return json(LEARN, s, 'meta.json').drills ?? []; } catch { return []; } });
const drillSlugs = args.length ? [...new Set([...names.filter((a) => folders(DRILLS).includes(a)), ...lessonDrills])] : folders(DRILLS);
const slugs = args.length ? names.filter((a) => folders(PROBLEMS).includes(a)) : folders(PROBLEMS);
const stageSlugs = args.length ? names.filter((a) => folders(PROJECT).includes(a)) : folders(PROJECT);
const exerciseSlugs = args.length ? names.filter((a) => folders(DEBUGGING).includes(a)) : folders(DEBUGGING);
// One round of an interview or a puzzle can be checked by itself, as slug/2.
const namesIn = (dir) => (args.length ? names.filter((a) => folders(dir).includes(a.replace(/\/\d+$/, ''))) : folders(dir));
const interviewNames = namesIn(INTERVIEWS), puzzleNames = namesIn(PUZZLES);
const unknown = names.filter((a) => ![LEARN, DRILLS, PROBLEMS, DEBUGGING, PROJECT].some((d) => folders(d).includes(a)) && !interviewNames.includes(a) && !puzzleNames.includes(a));
const mcqFiles = args.length
  ? args.filter((a) => a.endsWith('.json')).map((a) => path.basename(a))
  : fs.readdirSync(MCQ).filter((f) => f.endsWith('.json'));

let bad = 0;
function reportLine(ok, what, detail = '', print = console.log) {
  if (!ok) bad++;
  print(`${ok ? 'ok  ' : 'FAIL'} ${what}${detail ? `\n     ${detail.trim().replaceAll('\n', '\n     ')}` : ''}`);
}

// Slots are shared by every validate.js on this computer, so running several at once can't overload it.
// A job with speed tests takes every slot, so nothing else disturbs its timing. Slots are always taken
// in order, and only those jobs hold more than one, so they can't deadlock.
const SLOTS = [0, 1, 2, 3, 4].map((i) => path.join(os.tmpdir(), `daemon-validate-${i}.lock`));
const held = new Set();
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
process.on('exit', () => held.forEach((f) => fs.rmSync(f, { force: true })));
process.on('SIGINT', () => process.exit(130));
process.on('SIGTERM', () => process.exit(143));

function tryLock(file) {
  try {
    fs.writeFileSync(file, String(process.pid), { flag: 'wx' });
    held.add(file);
    return true;
  } catch (e) {
    if (!['EEXIST', 'EPERM', 'EACCES'].includes(e.code)) throw e;
  }
  try {
    const pid = Number(fs.readFileSync(file, 'utf8'));
    if (pid) process.kill(pid, 0);
  } catch (e) {
    if (e.code === 'ESRCH') fs.rmSync(file, { force: true }); // its owner was killed
  }
  return false;
}
const unlock = (file) => { held.delete(file); fs.rmSync(file, { force: true }); };

// Only the job at the front of the line looks for a slot. If they all did, checking the lock files
// would take up the whole program once there are hundreds of them.
let line = Promise.resolve();

async function withSlot(alone, job) {
  const mine = [], before = line;
  let next;
  line = new Promise((r) => { next = r; });
  try {
    await before;
    try {
      if (alone) {
        for (const f of SLOTS) { while (!tryLock(f)) await sleep(50); mine.push(f); }
      } else {
        while (!mine.length) {
          const f = SLOTS.find(tryLock);
          if (f) mine.push(f); else await sleep(50);
        }
      }
    } finally {
      next();
    }
    return await job();
  } finally {
    mine.forEach(unlock);
  }
}
const report = (ok, what, detail) => reportLine(ok, what, detail);
const failures = (r) => r.compiler || r.messages?.join('\n')
  || r.tests.filter((t) => !['pass', 'skipped'].includes(t.status)).map((t) => `[${t.kind}] ${t.name}: ${t.status} ${t.message}`).join('\n');

for (const a of unknown) report(false, `${a}: no such lesson, drill, problem, debugging exercise, project stage, interview or puzzle`);

// Speed tests are left until the rest pass, since only they need the computer to themselves.
function judgeCode(request, timed) {
  const run = (alone) => withSlot(alone, () => runJudge({ ...request, mode: 'submit', skipPerf: timed && !alone }));
  return run(false).then((r) => (timed && r.status === 'accepted' ? run(true) : r))
    .catch((e) => ({ status: 'judge_error', compiler: e.message, tests: [] }));
}

// Every file is judged as soon as a slot is free. The report for each folder is printed in one piece.
async function checkFolder({ slug, drill = false, stage = false, debugging = false }) {
  const lines = [];
  const report = (ok, what, detail) => reportLine(ok, what, detail, (l) => lines.push(l));
  const done = () => { if (lines.length) console.log(lines.join('\n')); };
  const dir = path.join(drill ? DRILLS : stage ? PROJECT : debugging ? DEBUGGING : PROBLEMS, slug);
  const read = (f) => fs.readFileSync(path.join(dir, f), 'utf8');
  const python = fs.existsSync(path.join(dir, 'tests.py'));
  const [tests, starterFile, solution] = python ? ['tests.py', ...(fs.existsSync(path.join(dir, 'starter.sql')) ? ['starter.sql', 'solution.sql'] : ['starter.py', 'solution.py'])] : ['tests.cpp', 'starter.hpp', 'solution.hpp'];
  let meta;
  try {
    meta = JSON.parse(read('meta.json'));
    if (!drill && !/^## Prerequisites\n[^]*?\n## Task\n/.test(read('description.md').replaceAll('\r', ''))) throw new Error('description.md must start with Prerequisites, then Task');
    for (const f of [...(drill ? ['description.md'] : ['editorial.md']), starterFile, solution, tests]) read(f);
    if (debugging) {
      const issue = findingsIssue(JSON.parse(read('findings.json')), read(starterFile).split('\n').length);
      if (issue) throw new Error(issue);
    }
  } catch (e) {
    report(false, slug, e.message);
    return done();
  }
  const missing = ['title', 'difficulty', 'topics', 'summary', 'estimatedMinutes', 'hints', ...(drill ? [] : stage ? ['order', 'file'] : debugging ? ['order'] : ['order', 'related'])]
    .filter((k) => meta[k] === undefined);
  report(!missing.length && ['easy', 'medium', 'hard'].includes(meta.difficulty), `${slug} meta.json`,
    missing.length ? `missing: ${missing.join(', ')}` : '');

  const timed = /^\s*(PERF_TEST|@perf)\(/m.test(read(tests));
  const files = stage ? asMap(stageFiles(PROJECT, slug)) : {};
  const judge = (f) => judgeCode({ problemDir: dir, code: read(f), files }, timed);

  const wrongDir = path.join(dir, 'wrong');
  const wrong = fs.existsSync(wrongDir) ? fs.readdirSync(wrongDir) : [];
  const [sol, starter, ...rest] = await Promise.all([solution, starterFile, ...wrong.map((w) => `wrong/${w}`)].map(judge));
  const slowest = Math.max(0, ...sol.tests.map((t) => t.ms));
  const metrics = sol.tests.flatMap((t) => t.metrics).map((m) => `${m.name}: ${m.value} ${m.unit}`).join('\n');
  report(sol.status === 'accepted' && !sol.warnings,
    `${slug} solution: ${sol.status}, ${sol.tests.length} tests, slowest ${slowest} ms`,
    sol.status === 'accepted' ? sol.warnings + metrics : failures(sol));

  report(starter.status === 'failed', `${slug} starter: ${starter.status} (want failed)`,
    starter.status === 'failed' ? '' : failures(starter));

  const least = drill ? 1 : 2;
  report(wrong.length >= least, `${slug} has ${wrong.length} wrong solutions (want ${least} or more)`);
  for (const [i, w] of wrong.entries()) {
    const r = rest[i];
    report(['failed', 'rejected'].includes(r.status), `${slug} wrong/${w}: ${r.status} (want failed or rejected)`, failures(r));
  }
  done();
}
await Promise.all([...drillSlugs.map((slug) => ({ slug, drill: true })), ...slugs.map((slug) => ({ slug })), ...stageSlugs.map((slug) => ({ slug, stage: true })), ...exerciseSlugs.map((slug) => ({ slug, debugging: true }))].map(checkFolder));

// Each round starts from the code before it: the starter, then the last round's solution. That must not pass already,
// but from round 2 it may fail to compile, since a new requirement can add to the interface.
async function checkInterview(name, puzzle = false) {
  const [slug, only] = name.split('/');
  try {
    const { rounds, know = [] } = await loadInterview(path.join(puzzle ? PUZZLES : INTERVIEWS, slug), { puzzle });
    const allLessons = tracks.flatMap((t) => t.lessons);
    const badKnow = know.flatMap((k) => k.lessons).filter((l) => !allLessons.includes(l));
    if (badKnow.length) throw new Error(`"know" has unknown lessons: ${badKnow.join(', ')}`);
    if (only && !rounds[only - 1]) throw new Error(`has no round ${only}`);
    await Promise.all(rounds.map(async (round, i) => {
      if (only && Number(only) !== i + 1) return;
      const lines = [];
      const report = (ok, what, detail) => reportLine(ok, what, detail, (l) => lines.push(l));
      const at = `${slug}/${i + 1}`;
      const file = (f) => fs.readFileSync(path.join(round.dir, f), 'utf8');
      const timed = /^\s*PERF_TEST\(/m.test(file('tests.cpp'));
      const judge = (code) => judgeCode({ problemDir: round.dir, code }, timed);
      const wrongDir = path.join(round.dir, 'wrong');
      const wrong = fs.existsSync(wrongDir) ? fs.readdirSync(wrongDir) : [];
      const before = i ? fs.readFileSync(path.join(rounds[i - 1].dir, 'solution.hpp'), 'utf8') : file('starter.hpp');
      const [sol, start, ...rest] = await Promise.all([file('solution.hpp'), before, ...wrong.map((w) => file(`wrong/${w}`))].map(judge));
      const metrics = sol.tests.flatMap((t) => t.metrics).map((m) => `${m.name}: ${m.value} ${m.unit}`).join('\n');
      report(sol.status === 'accepted' && !sol.warnings, `${at} solution: ${sol.status}, ${sol.tests.length} tests`, sol.status === 'accepted' ? sol.warnings + metrics : failures(sol));
      const allowed = i ? ['failed', 'compile_error'] : ['failed'];
      report(allowed.includes(start.status), `${at} ${i ? 'code from the round before' : 'starter'}: ${start.status} (want ${allowed.join(' or ')})`, start.status === 'failed' && i ? failures(start) : '');
      report(wrong.length >= 1, `${at} has ${wrong.length} wrong solutions (want 1 or more)`);
      wrong.forEach((w, n) => report(['failed', 'rejected'].includes(rest[n].status), `${at} wrong/${w}: ${rest[n].status} (want failed or rejected)`, failures(rest[n])));
      const unknownLessons = round.lessons.filter((l) => !allLessons.includes(l));
      report(!unknownLessons.length && !`${round.prompt}${round.ask}${round.points}${JSON.stringify([round.clarify ?? '', round.hints, know])}${file('editorial.md')}`.includes('—'), `${at} text`, unknownLessons.length ? `unknown lessons: ${unknownLessons.join(', ')}` : '');
      console.log(lines.join('\n'));
    }));
  } catch (e) {
    report(false, `${puzzle ? 'puzzles' : 'interviews'}/${slug}`, e.message);
  }
}
await Promise.all([...interviewNames.map((n) => checkInterview(n)), ...puzzleNames.map((n) => checkInterview(n, true))]);

const mcqIds = new Set(fs.readdirSync(MCQ).filter((f) => f.endsWith('.json')).flatMap((f) => json(MCQ, f).map((q) => q.id)));
const checkIds = new Set();
for (const slug of lessonSlugs) {
  const errs = [];
  let checks = [];
  try {
    const meta = json(LEARN, slug, 'meta.json');
    const text = fs.readFileSync(path.join(LEARN, slug, 'lesson.md'), 'utf8');
    checks = json(LEARN, slug, 'checks.json');
    for (const k of ['title', 'summary', 'minutes', 'drills', 'problems', 'questions']) if (meta[k] === undefined) errs.push(`meta.json is missing ${k}`);
    for (const d of meta.drills ?? []) if (!folders(DRILLS).includes(d)) errs.push(`no drill called ${d}`);
    for (const p of meta.problems ?? []) if (!folders(PROBLEMS).includes(p)) errs.push(`no problem called ${p}`);
    for (const q of meta.questions ?? []) if (!mcqIds.has(q)) errs.push(`no question called ${q}`);
    if (/^# /m.test(text.replace(/```[^]*?```/g, ''))) errs.push('lesson.md must not have a top-level heading: the page adds the title');
    if (text.includes('—')) errs.push('lesson.md has an em dash');
    for (const [, l] of text.matchAll(/\]\(\/learn\/([\w-]+)\)/g)) if (!tracks.some((t) => t.lessons.includes(l))) errs.push(`links to an unknown lesson: ${l}`);
    if (checks.length < 3) errs.push('needs 3 or more checks');
  } catch (e) {
    errs.push(e.message);
  }
  for (const c of checks) {
    const err = (m) => errs.push(`${c.id}: ${m}`);
    if (!c.id?.startsWith(slug) || checkIds.has(c.id)) err('the id must start with the lesson slug and be unique');
    checkIds.add(c.id);
    if (!c.question || !c.explanation) err('missing question or explanation');
    if (Number.isFinite(c.answer)) continue;
    if (!Array.isArray(c.options) || c.options.length < 2 || c.options.length > 4) { err('needs a numeric answer or 2 to 4 options'); continue; }
    if (c.options.filter((o) => o.correct === true).length !== 1) err('needs exactly one correct option');
    if (c.options.some((o) => !o.text || !o.why)) err('every option needs text and why');
  }
  report(!errs.length, `learn/${slug}: ${checks.length} checks`, errs.join('\n'));
}
if (!args.length) {
  const used = new Set(lessonDrills);
  const orphans = drillSlugs.filter((d) => !used.has(d));
  report(!orphans.length, 'every drill belongs to a lesson', orphans.join(', '));
}

const ids = new Set();
for (const f of mcqFiles) {
  let qs;
  try {
    qs = JSON.parse(fs.readFileSync(path.join(MCQ, f), 'utf8'));
  } catch (e) {
    report(false, `mcq/${f}`, e.message);
    continue;
  }
  const errs = [];
  for (const q of qs) {
    const err = (m) => errs.push(`${q.id}: ${m}`);
    if (!q.id || ids.has(q.id)) err('missing or duplicate id');
    ids.add(q.id);
    if (!q.topic || !q.question || !q.explanation) err('missing topic, question or explanation');
    if (!['easy', 'medium', 'hard'].includes(q.difficulty)) err('bad difficulty');
    if (!Array.isArray(q.options) || q.options.length !== 4) { err('needs 4 options'); continue; }
    if (q.options.filter((o) => o.correct === true).length !== 1) err('needs exactly one correct option');
    if (q.options.some((o) => !o.text || !o.why)) err('every option needs text and why');
    if (new Set(q.options.map((o) => o.text)).size !== 4) err('duplicate options');
  }
  report(!errs.length, `mcq/${f}: ${qs.length} questions`, errs.join('\n'));
}

console.log(bad ? `\n${bad} problem(s) found` : '\nAll good');
process.exit(bad ? 1 : 0);
