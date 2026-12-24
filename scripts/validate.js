// Checks question content. Usage: node scripts/validate.js [problem-slug | mcq-file.json]...
// For each problem: the reference solution must be accepted without warnings, the starter must compile
// but not pass, and every file in wrong/ must compile (or be rejected) and not pass.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { runJudge } from '../judge/index.js';

const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const PROBLEMS = path.join(ROOT, 'problems');
const MCQ = path.join(ROOT, 'mcq');
const args = process.argv.slice(2);
const slugs = args.length
  ? args.filter((a) => !a.endsWith('.json'))
  : fs.readdirSync(PROBLEMS).filter((d) => fs.existsSync(path.join(PROBLEMS, d, 'meta.json')));
const mcqFiles = args.length
  ? args.filter((a) => a.endsWith('.json')).map((a) => path.basename(a))
  : fs.readdirSync(MCQ).filter((f) => f.endsWith('.json'));

let bad = 0;
function report(ok, what, detail = '') {
  if (!ok) bad++;
  console.log(`${ok ? 'ok  ' : 'FAIL'} ${what}${detail ? `\n     ${detail.trim().replaceAll('\n', '\n     ')}` : ''}`);
}
const failures = (r) => r.compiler || r.messages?.join('\n')
  || r.tests.filter((t) => !['pass', 'skipped'].includes(t.status)).map((t) => `[${t.kind}] ${t.name}: ${t.status} ${t.message}`).join('\n');

for (const slug of slugs) {
  const dir = path.join(PROBLEMS, slug);
  const read = (f) => fs.readFileSync(path.join(dir, f), 'utf8');
  let meta;
  try {
    meta = JSON.parse(read('meta.json'));
    if (!/^## Prerequisites\n[^]*?\n## Task\n/.test(read('description.md').replaceAll('\r', ''))) throw new Error('description.md must start with Prerequisites, then Task');
    for (const f of ['editorial.md', 'starter.hpp', 'solution.hpp', 'tests.cpp']) read(f);
  } catch (e) {
    report(false, slug, e.message);
    continue;
  }
  const missing = ['title', 'difficulty', 'topics', 'order', 'summary', 'estimatedMinutes', 'hints', 'related']
    .filter((k) => meta[k] === undefined);
  report(!missing.length && ['easy', 'medium', 'hard'].includes(meta.difficulty), `${slug} meta.json`,
    missing.length ? `missing: ${missing.join(', ')}` : '');

  const judge = (f) => runJudge({ problemDir: dir, code: read(f), mode: 'submit' })
    .catch((e) => ({ status: 'judge_error', compiler: e.message, tests: [] }));

  const sol = await judge('solution.hpp');
  const slowest = Math.max(0, ...sol.tests.map((t) => t.ms));
  const metrics = sol.tests.flatMap((t) => t.metrics).map((m) => `${m.name}: ${m.value} ${m.unit}`).join('\n');
  report(sol.status === 'accepted' && !sol.warnings,
    `${slug} solution: ${sol.status}, ${sol.tests.length} tests, slowest ${slowest} ms`,
    sol.status === 'accepted' ? sol.warnings + metrics : failures(sol));

  const starter = await judge('starter.hpp');
  report(starter.status === 'failed', `${slug} starter: ${starter.status} (want failed)`,
    starter.status === 'failed' ? '' : failures(starter));

  const wrongDir = path.join(dir, 'wrong');
  const wrong = fs.existsSync(wrongDir) ? fs.readdirSync(wrongDir) : [];
  report(wrong.length >= 2, `${slug} has ${wrong.length} wrong solutions (want 2 or more)`);
  for (const w of wrong) {
    const r = await judge(`wrong/${w}`);
    report(['failed', 'rejected'].includes(r.status), `${slug} wrong/${w}: ${r.status} (want failed or rejected)`, failures(r));
  }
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
