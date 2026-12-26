// Local-only web server. It compiles and runs code it is sent, so `guard` must stop every request
// that didn't come from this site's own pages.
import crypto from 'node:crypto';
import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { runJudge } from './judge/index.js';
import { createContent } from './lib/content.js';
import { markNotes } from './lib/findings.js';
import { createAnswers } from './lib/answers.js';
import { createInterviews } from './lib/interviews.js';
import { interviewPlaces } from './lib/path.js';
import { createMocks } from './lib/mocks.js';
import { lessonProgress, own, problemProgress } from './lib/progress.js';
import { asMap, stageFiles } from './lib/project.js';
import { createCustomReviews, customEntries, customTimer, drillReview, finishCustom } from './lib/custom-reviews.js';
import { daysAfter, plan, quickSchedule } from './lib/review.js';
import { createRealInterviews } from './lib/real-interviews.js';
import { createStore } from './lib/store.js';
import { createStories } from './lib/stories.js';
import { search } from './lib/search.js';
import { dayFrom, studyPlan } from './lib/study-plan.js';

const ROOT = path.dirname(fileURLToPath(import.meta.url));
const PUBLIC = path.join(ROOT, 'public');
const PROJECT = path.join(ROOT, 'project');
const PORT = Number(process.env.PORT || 4173);
const DATA_DIR = path.resolve(process.env.DATA_DIR || path.join(ROOT, 'data'));
const MAX_BODY = 512 * 1024;
const MAX_CODE = 200_000;
const MAX_NOTE = 20_000;
const JUDGE_DEADLINE_MS = 10 * 60_000;

const content = createContent(ROOT);
const store = createStore(DATA_DIR);

class HttpError extends Error {
  constructor(status, message, extra = {}) { super(message); this.status = status; this.extra = extra; }
}

// ---------- Security ----------

const HOSTS = new Set([`localhost:${PORT}`, `127.0.0.1:${PORT}`]);
if (PORT === 80) HOSTS.add('localhost').add('127.0.0.1');

function guard(req) {
  const host = (req.headers.host || '').toLowerCase();
  if (!HOSTS.has(host)) throw new HttpError(403, 'Unknown host'); // stops DNS rebinding
  const { origin, 'sec-fetch-site': site } = req.headers;
  if (origin !== undefined && origin !== `http://${host}`) throw new HttpError(403, 'Requests from other sites are not allowed');
  // "same-site" is refused too: it includes other servers on localhost.
  if (site !== undefined && site !== 'same-origin' && site !== 'none') {
    throw new HttpError(403, 'Requests from other sites are not allowed. If you followed a link here, type the address instead.');
  }
  if (req.method !== 'GET' && req.method !== 'HEAD') {
    const type = (req.headers['content-type'] || '').split(';')[0].trim().toLowerCase();
    if (type !== 'application/json') throw new HttpError(415, 'Send application/json');
  }
}

// ---------- Static files ----------

// The only npm files that are served, keyed by the import name the pages use.
const MODULES = {
  '@codemirror/autocomplete': 'dist/index.js',
  '@codemirror/commands': 'dist/index.js',
  '@codemirror/lang-cpp': 'dist/index.js',
  '@codemirror/lang-python': 'dist/index.js',
  '@codemirror/lang-sql': 'dist/index.js',
  '@codemirror/language': 'dist/index.js',
  '@codemirror/search': 'dist/index.js',
  '@codemirror/state': 'dist/index.js',
  '@codemirror/streamparser': 'dist/index.js',
  '@codemirror/view': 'dist/index.js',
  '@lezer/common': 'dist/index.js',
  '@lezer/cpp': 'dist/index.js',
  '@lezer/highlight': 'dist/index.js',
  '@lezer/lr': 'dist/index.js',
  '@lezer/python': 'dist/index.js',
  '@marijn/find-cluster-break': 'src/index.js',
  crelt: 'index.js',
  dompurify: 'dist/purify.es.mjs',
  marked: 'lib/marked.esm.js',
  'style-mod': 'src/style-mod.js',
  'w3c-keyname': 'index.js',
};
const FONTS = ['next', 'mono'].flatMap((face) => ['latin', 'latin-ext'].flatMap((set) =>
  (face === 'mono' ? ['normal'] : ['normal', 'italic']).map((style) => {
    const name = `atkinson-hyperlegible-${face}`;
    return [`/fonts/${name}-${set}-wght-${style}.woff2`, `@fontsource-variable/${name}/files/${name}-${set}-wght-${style}.woff2`];
  })));
const VENDOR = new Map([
  ...Object.entries(MODULES).map(([name, file]) => [`/vendor/${name}.js`, `${name}/${file}`]),
  ...FONTS,
].map(([url, file]) => [url, path.join(ROOT, 'node_modules', file)]));

const IMPORT_MAP = JSON.stringify({ imports: Object.fromEntries(Object.keys(MODULES).map((n) => [n, `/vendor/${n}.js`])) });
const CSP = [
  "default-src 'none'",
  `script-src 'self' 'sha256-${crypto.createHash('sha256').update(IMPORT_MAP).digest('base64')}'`,
  "style-src 'self' 'unsafe-inline'", // CodeMirror adds its own style element
  "img-src 'self' data:", "connect-src 'self'", "font-src 'self'",
  "base-uri 'none'", "form-action 'none'", "frame-ancestors 'none'",
].join('; ');
const HEADERS = {
  'Content-Security-Policy': CSP,
  'Cross-Origin-Opener-Policy': 'same-origin',
  'Cross-Origin-Resource-Policy': 'same-origin',
  'Referrer-Policy': 'no-referrer',
  'X-Content-Type-Options': 'nosniff',
  'X-Frame-Options': 'DENY',
};
const TYPES = {
  '.html': 'text/html; charset=utf-8', '.css': 'text/css; charset=utf-8', '.js': 'text/javascript; charset=utf-8',
  '.mjs': 'text/javascript; charset=utf-8', '.svg': 'image/svg+xml', '.woff2': 'font/woff2',
};
const PAGES = [/^\/$/, /^\/roadmap$/, /^\/learn$/, /^\/learn\/[^/]+$/, /^\/drills\/[^/]+$/, /^\/problems$/, /^\/problems\/[^/]+$/, /^\/debugging$/, /^\/debugging\/[^/]+$/, /^\/project$/, /^\/project\/[^/]+$/, /^\/questions$/, /^\/questions\/practise$/, /^\/wrong$/, /^\/review$/, /^\/mock$/, /^\/mock\/\d+$/, /^\/mock\/stories$/, /^\/mock\/changing\/\d+$/, /^\/interviews$/, /^\/puzzles$/, /^\/puzzles\/\d+$/];

function publicFiles() {
  return new Map(fs.readdirSync(PUBLIC, { recursive: true, withFileTypes: true }).filter((e) => e.isFile())
    .map((e) => path.join(e.parentPath, e.name))
    .map((f) => [`/${path.relative(PUBLIC, f).replaceAll('\\', '/')}`, f]));
}

function serveStatic(req, res, url) {
  if (req.method !== 'GET' && req.method !== 'HEAD') throw new HttpError(405, 'Method not allowed');
  // Exact matches against known files only, so no path is ever built from the request.
  const file = VENDOR.get(url) ?? publicFiles().get(PAGES.some((p) => p.test(url)) ? '/index.html' : url);
  if (!file) throw new HttpError(404, 'Not found');
  let body;
  try {
    body = fs.readFileSync(file);
  } catch (e) {
    if (e.code === 'ENOENT') throw new HttpError(404, `${path.relative(ROOT, file)} is missing. Run npm install.`);
    throw e;
  }
  if (file.endsWith('index.html')) body = Buffer.from(body.toString('utf8').replace('<!--importmap-->', () => `<script type="importmap">${IMPORT_MAP}</script>`));
  const etag = `"${crypto.createHash('sha1').update(body).digest('base64url')}"`;
  const headers = { 'Content-Type': TYPES[path.extname(file)] || 'application/octet-stream', 'Cache-Control': 'no-cache', ETag: etag };
  if (req.headers['if-none-match'] === etag) return void res.writeHead(304, headers).end();
  res.writeHead(200, { ...headers, 'Content-Length': body.length }).end(req.method === 'HEAD' ? undefined : body);
}

// ---------- Requests and responses ----------

function sendJson(res, status, value) {
  const body = Buffer.from(JSON.stringify(value));
  res.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8', 'Cache-Control': 'no-store', 'Content-Length': body.length }).end(body);
}

function readJson(req, res) {
  return new Promise((resolve, reject) => {
    const tooBig = () => {
      res.setHeader('Connection', 'close');
      res.on('finish', () => setTimeout(() => req.destroy(), 200)); // let the client read the reply first
      req.removeAllListeners('data');
      req.resume();
      reject(new HttpError(413, 'That request is too large'));
    };
    if (Number(req.headers['content-length']) > MAX_BODY) return tooBig();
    const chunks = [];
    let size = 0;
    req.on('data', (d) => {
      size += d.length;
      if (size > MAX_BODY) tooBig(); else chunks.push(d);
    });
    req.on('error', reject);
    req.on('end', () => {
      try {
        const value = JSON.parse(Buffer.concat(chunks).toString('utf8'));
        if (value === null || typeof value !== 'object' || Array.isArray(value)) throw new Error();
        resolve(value);
      } catch {
        reject(new HttpError(400, 'The request body must be a JSON object'));
      }
    });
  });
}

function checkCode(code) {
  if (typeof code !== 'string') throw new HttpError(400, 'code must be a string');
  if (code.length > MAX_CODE) throw new HttpError(413, `Code is limited to ${MAX_CODE.toLocaleString('en-GB')} characters`);
  return code;
}

// ---------- Progress helpers ----------

// `kind` is "problems", "drills", "debugging" or "project" (one of its stages). All are stored and judged in the same way.
const KINDS = ['problems', 'drills', 'debugging', 'project'];
function problemEntry(data, kind, slug) {
  const all = data[kind] ??= {};
  return own(all, slug) ?? (all[slug] = { submissions: [] });
}

// The user's latest accepted code for a stage of the project, or null.
const acceptedCode = (data) => (slug) => own(data.project, slug)?.submissions.findLast((s) => s.status === 'accepted')?.code ?? null;

const submissionSummary = ({ id, at, status, passed, total }) => ({ id, at, status, passed, total });

// Submissions are kept for good, so store less of any very long output.
function compactResult(r) {
  return {
    ...r,
    ...(r.compiler && { compiler: r.compiler.slice(0, 6000) }),
    tests: r.tests.map((t) => ({ ...t, stdout: t.stdout.slice(0, 1500), stderr: t.stderr.slice(0, 3000) })),
  };
}

// ---------- Judge ----------

let judgeQueue = Promise.resolve();

// Runs jobs one at a time. `cancelled` is checked when a job reaches the front.
function enqueue(job, cancelled) {
  const run = judgeQueue.then(() => (cancelled() ? null : job()));
  judgeQueue = run.catch(() => {});
  return run;
}

function withDeadline(promise) {
  let timer;
  const deadline = new Promise((_, reject) => {
    timer = setTimeout(() => reject(new Error('The judge did not finish within 10 minutes. Run "wsl --shutdown" in a terminal, then try again.')), JUDGE_DEADLINE_MS);
  });
  return Promise.race([promise, deadline]).finally(() => clearTimeout(timer));
}

// Adds the source of each failing test, so "tests.cpp:42" or "tests.py:42" means something on the page.
function attachSources(result, testsSrc) {
  const lines = testsSrc.split('\n');
  for (const t of result.tests) {
    if (t.status === 'pass' || t.status === 'skipped') continue;
    const start = lines.findIndex((l) => /^\s*(SAMPLE|TEST|THREAD_TEST|PERF_TEST|@sample|@test|@perf)\(/.test(l) && l.includes(`("${t.name}")`));
    if (start < 0) continue;
    let length;
    if (lines[start].startsWith('@')) { // Python: up to the next line that isn't indented, after the "def"
      const next = lines.slice(start + 2).findIndex((l) => /^\S/.test(l));
      length = next < 0 ? lines.length - start : next + 2;
      while (!lines[start + length - 1].trim()) length--;
    } else length = lines.slice(start).findIndex((l) => l.startsWith('}')) + 1;
    if (length > 0) t.source = { line: start + 1, code: lines.slice(start, start + length).join('\n') };
  }
}

async function readSubmission(req, res) {
  const body = await readJson(req, res);
  checkCode(body.code);
  if (body.mode !== 'run' && body.mode !== 'submit') throw new HttpError(400, 'mode must be "run" or "submit"');
  return { ...body, sentAt: Date.now() };
}

async function handleJudge(req, res, kind, problem) {
  const { code, mode, mock, reference, sentAt } = await readSubmission(req, res);
  const slug = problem.meta.slug;
  await judgeAndReply(res, {
    // `reference` builds a stage on the reference code for earlier stages, even where the user has their own.
    job: () => ({ problemDir: problem.dir, code, mode, files: kind === 'project' ? asMap(stageFiles(PROJECT, slug, reference === true ? undefined : acceptedCode(store.read()))) : {} }),
    tests: problem.tests,
    save: (result) => store.update((data) => {
      const p = problemEntry(data, kind, slug);
      p.lastAt = Date.now();
      if (mode !== 'submit') return;
      const s = {
        id: (p.submissions.at(-1)?.id ?? 0) + 1, at: p.lastAt, status: result.status,
        passed: result.tests.filter((t) => t.status === 'pass').length, total: result.tests.length,
        code, result: compactResult(result),
      };
      p.submissions.push(s);
      result.submission = submissionSummary(s);
      if (s.status === 'accepted') finishCustom(data, kind, slug, s.at);
      result.timer = customTimer(data, kind, slug);
      if (mock !== undefined) result.counted = mocks.record(data, mock, { type: kind.slice(0, -1), slug, at: sentAt, status: s.status, passed: s.passed, total: s.total });
    }),
  });
}

// The same for the current round of an interview with follow-ups, or of a puzzle.
async function handleInterviewJudge(req, res, interviews, id) {
  const { code, mode, sentAt } = await readSubmission(req, res);
  const { round, problemDir, tests } = await interviews.judging(id);
  await judgeAndReply(res, {
    job: () => ({ problemDir, code, mode }),
    tests,
    save: (result) => {
      if (mode !== 'submit') return;
      const passed = result.tests.filter((t) => t.status === 'pass').length;
      result.counted = store.update((data) => interviews.record(data, id, round, { at: sentAt, code, status: result.status, passed, total: result.tests.length, failing: failingTests(result) }));
    },
  });
}

// What Claude needs in order to ask about a submission that failed.
const failingTests = (r) => [
  ...(r.messages ?? []).map((m) => ({ name: 'Not allowed', message: String(m).slice(0, 500) })),
  ...(r.compiler && r.status !== 'accepted' ? [{ name: 'The compiler', message: r.compiler.slice(0, 2000) }] : []),
  ...r.tests.filter((t) => !['pass', 'skipped'].includes(t.status)).slice(0, 10).map((t) => ({ name: t.name, message: `${t.status}: ${t.message ?? ''}`.slice(0, 500) })),
];

// Runs `job` when the judge is free, passes the result to `save`, which may add to it, and sends it.
async function judgeAndReply(res, { job, tests, save }) {
  // Browsers give up on a silent connection after 5 minutes, so send spaces (valid before JSON) while waiting.
  // This fixes the HTTP status at 200, so a judge failure is reported as status "judge_error".
  res.writeHead(200, { 'Content-Type': 'application/json; charset=utf-8', 'Cache-Control': 'no-store' });
  res.write(' ');
  const heartbeat = setInterval(() => res.write(' '), 15_000);
  let result;
  try {
    const request = job();
    result = await enqueue(() => withDeadline(runJudge(request)), () => res.destroyed);
    if (!result) return;
    attachSources(result, await tests());
  } catch (e) {
    console.error(e.message);
    return void res.end(JSON.stringify({ status: 'judge_error', message: e.message, tests: [] }));
  } finally {
    clearInterval(heartbeat);
  }

  try {
    save(result);
  } catch (e) {
    console.error(e);
    result.saveError = `This result couldn't be saved: ${e.message}`;
  }
  res.end(JSON.stringify(result));
}

// ---------- API ----------

const questionView = (q, attempts) => ({
  id: q.id, topic: q.topic, difficulty: q.difficulty, question: q.question,
  options: q.options.map((o) => o.text), attempts,
});
const answerView = (q) => ({
  correctIndex: q.options.findIndex((o) => o.correct === true),
  whys: q.options.map((o) => (typeof o.why === 'string' ? o.why : '')),
  explanation: q.explanation,
});

async function findProblem(kind, slug) {
  const p = await { problems: content.problem, drills: content.drill, debugging: content.exercise, project: content.stage }[kind](slug);
  if (!p) throw new HttpError(404, 'No such problem, or its files are incomplete');
  return p;
}
async function notesView(problem, saved = { list: [], compared: false }) {
  if (!saved.compared) return { list: saved.list, findings: null };
  const { notes, findings } = markNotes(await problem.findings(), saved.list);
  return { list: notes, findings };
}
async function findQuestion(id) {
  const q = (await content.questions()).list.find((x) => x.id === id);
  if (!q) throw new HttpError(404, 'No such question');
  return q;
}
async function fileOr404(promise, name) {
  try {
    return await promise;
  } catch (e) {
    if (e.code === 'ENOENT') throw new HttpError(404, `The ${name} hasn't been written yet`);
    throw e;
  }
}

// ---------- Lessons ----------

const allLessons = ({ tracks }) => tracks.flatMap((t) => t.lessons);

// Lessons whose `field` (drills, problems or questions) includes `id`.
async function lessonsFor(field, id) {
  return allLessons(await content.lessons()).filter((l) => l[field]?.includes(id)).map(({ slug, title }) => ({ slug, title }));
}

const lessonSummary = (l, data) => ({ slug: l.slug, title: l.title, summary: l.summary, minutes: l.minutes, ...lessonProgress(l, data) });

// The drills or problems called `slugs`, in that order, with their progress.
const codeSummaries = (kind, list, slugs, data) => slugs.map((s) => list.find((m) => m.slug === s)).filter(Boolean)
  .map((m) => ({ slug: m.slug, title: m.title, summary: m.summary, estimatedMinutes: m.estimatedMinutes, difficulty: m.difficulty, status: problemProgress(own(data[kind], m.slug)).status }));

const checkView = (c, attempts) => ({
  id: c.id, question: c.question, options: c.options?.map((o) => o.text) ?? null, unit: c.unit ?? '',
  last: attempts.at(-1) ?? null, ...(attempts.length && { result: checkAnswer(c) }),
});

const fail = (status, message) => { throw new HttpError(status, message); };
const { checkAnswer, parseAnswer, isCorrect } = createAnswers(fail);
const mocks = createMocks({ content, store, views: { answer: checkAnswer, parseAnswer, isCorrect }, fail });
const interviews = createInterviews({ dir: path.join(ROOT, 'interviews'), store, fail });
const puzzles = createInterviews({ dir: path.join(ROOT, 'puzzles'), store, fail, puzzle: true });
const stories = createStories({ file: path.join(ROOT, 'behavioural', 'questions.json'), store, fail });
const customReviews = createCustomReviews({ store, titleOf: async (kind, slug) => (KINDS.includes(kind) ? (await findProblem(kind, slug)).meta.title : fail(400, `kind must be one of ${KINDS.join(', ')}`)), fail });
const realInterviews = createRealInterviews({ content, store, fail });
const roadmapInterviews = (learn) => interviewPlaces(learn, { mocks, interviews, puzzles, store });

async function planView() {
  const lists = [content.lessons(), content.drills(), content.problems(), content.exercises(), content.stages(), content.questions()];
  const [learn, ...rest] = await Promise.all(lists);
  const places = await roadmapInterviews(learn);
  const data = store.read();
  if (!data.plan) return { plan: null };
  const [drills, problems, exercises, stages, questions] = rest.map((x) => x.list);
  return { plan: studyPlan({ learn, places, drills, problems, exercises, stages, questions, data }) };
}

// What to know before a puzzle, with the user's progress in the lessons that teach it.
function knowView(know, learn) {
  const lessons = new Map(allLessons(learn).map((l) => [l.slug, l])), data = store.read();
  return know.map((k) => ({ ...k, lessons: k.lessons.filter((s) => lessons.has(s)).map((slug) => ({ slug, title: lessons.get(slug).title, status: lessonProgress(lessons.get(slug), data).status })) }));
}

// One attempt at an interview that changes, or at a puzzle, with the titles of the lessons it mentions.
async function interviewView(from, id) {
  const [view, learn] = await Promise.all([from.get(id), content.lessons()]);
  const titles = new Map(allLessons(learn).map((l) => [l.slug, l.title]));
  for (const r of view.rounds) if (r.lessons) r.lessons = r.lessons.filter((slug) => titles.has(slug)).map((slug) => ({ slug, title: titles.get(slug) }));
  return { ...view, ...(view.know && { know: knowView(view.know, learn) }) };
}

// Keys are "METHOD /path", where ":x" matches one path segment.
const routes = {
  'GET /api/problems': async () => {
    const { list, issues } = await content.problems();
    const data = store.read();
    return {
      problems: list.map(({ hints, related, ...m }) => ({ ...m, ...problemProgress(own(data.problems, m.slug)) })),
      issues,
    };
  },
  'GET /api/learn': async () => {
    const [learn, drills, problems] = await Promise.all([content.lessons(), content.drills(), content.problems()]);
    const data = store.read();
    const { tracks, stages, issues } = learn;
    const code = (kind, { list }, slugs = []) => codeSummaries(kind, list, slugs, data);
    return {
      tracks: tracks.map((t) => ({ ...t, lessons: t.lessons.map((l) => lessonSummary(l, data)) })),
      stages: stages.map(({ id, title, summary, lessons, first }) => ({
        id, title, summary, lessons: lessons.map((l) => lessonSummary(l, data)),
        drills: code('drills', drills, [...new Set(lessons.flatMap((l) => l.drills))]),
        first: { drills: code('drills', drills, first?.drills), problems: code('problems', problems, first?.problems) },
      })),
      interviews: await roadmapInterviews(learn), issues,
    };
  },
  'GET /api/learn/:slug': async ({ slug }) => {
    const learn = await content.lessons();
    const { tracks, stages } = learn;
    const all = stages.flatMap((s) => s.lessons);
    const at = all.findIndex((l) => l.slug === slug);
    if (at < 0) throw new HttpError(404, 'No such lesson, or its files are incomplete');
    const lesson = all[at];
    const data = store.read();
    const [drills, problems] = await Promise.all([content.drills(), content.problems()]);
    const pick = (kind, { list }, slugs) => codeSummaries(kind, list, slugs, data);
    const link = (l) => (l ? { slug: l.slug, title: l.title } : null);
    return {
      ...lessonSummary(lesson, data), text: lesson.text, note: own(data.notes, slug)?.text ?? '', track: tracks.find((t) => t.lessons.includes(lesson)).title,
      checks: lesson.checks.map((c) => checkView(c, own(data.checks, c.id)?.attempts ?? [])),
      drills: pick('drills', drills, lesson.drills), problems: pick('problems', problems, lesson.problems),
      previous: link(all[at - 1]), next: link(all[at + 1]),
      interviews: learn.interviews.some((i) => i.after === slug) ? (await roadmapInterviews(learn)).filter((i) => i.after === slug) : [],
    };
  },
  'PUT /api/notes/:slug': async ({ slug }, { text }) => {
    if (typeof text !== 'string') throw new HttpError(400, 'text must be a string');
    if (text.length > MAX_NOTE) throw new HttpError(413, `Notes are limited to ${MAX_NOTE.toLocaleString('en-GB')} characters for each lesson`);
    if (!allLessons(await content.lessons()).some((l) => l.slug === slug)) throw new HttpError(404, 'No such lesson');
    store.update((data) => {
      if (text.trim()) (data.notes ??= {})[slug] = { text, at: Date.now() };
      else if (data.notes) delete data.notes[slug];
    });
    return {};
  },
  'GET /api/plan': () => planView(),
  'PUT /api/plan': async (_, { date, hours }) => {
    if (date === null) {
      store.update((data) => { delete data.plan; });
      return { plan: null };
    }
    const at = typeof date === 'string' ? dayFrom(date) : null;
    if (at === null || at < daysAfter(Date.now(), 0) || at > daysAfter(Date.now(), 730)) throw new HttpError(400, 'Choose a date from today, up to two years ahead');
    if (typeof hours !== 'number' || !(hours >= 0.5 && hours <= 16)) throw new HttpError(400, 'Hours a day must be from half an hour to 16');
    store.update((data) => { data.plan = { date, hours }; });
    return planView();
  },
  'POST /api/search': async (_, { q }) => {
    if (typeof q !== 'string' || q.length > 200) throw new HttpError(400, 'q must be a string of up to 200 characters');
    const [learn, ...rest] = await Promise.all([content.lessons(), content.drills(), content.problems(), content.exercises(), content.stages()]);
    const [drills, problems, exercises, stages] = rest.map((x) => x.list);
    const data = store.read();
    return { results: search(q, { lessons: allLessons(learn), drills, problems, exercises, stages, interviews: await roadmapInterviews(learn), puzzles: (await puzzles.list()).interviews, notes: data.notes, realInterviews: data.realInterviews }) };
  },
  'POST /api/checks/:id/answer': async ({ id }, { answer }) => {
    const lesson = allLessons(await content.lessons()).find((l) => l.checks.some((x) => x.id === id));
    if (!lesson) throw new HttpError(404, 'No such check');
    const c = lesson.checks.find((x) => x.id === id);
    const value = parseAnswer(c, answer);
    const last = { at: Date.now(), answer: value, correct: isCorrect(c, value) };
    const attempts = store.update((data) => {
      const saved = (data.checks ??= {})[id] ??= { attempts: [] };
      saved.attempts.push(last);
      return saved.attempts;
    });
    return { last, result: checkAnswer(c), review: quickSchedule(attempts), progress: lessonProgress(lesson, store.read()) };
  },
  'GET /api/project': async () => {
    const { list, issues } = await content.stages();
    const data = store.read();
    return { stages: list.map(({ hints, related, ...m }) => ({ ...m, ...problemProgress(own(data.project, m.slug)) })), issues };
  },
  'GET /api/debugging': async () => {
    const { list, issues } = await content.exercises();
    const data = store.read();
    return { exercises: list.map(({ hints, related, ...m }) => ({ ...m, ...problemProgress(own(data.debugging, m.slug)) })), issues };
  },
  // Saves the notes on an exercise. With `compare`, they're marked, and the findings are shown from then on.
  'PUT /api/debugging/:slug/notes': async ({ slug }, { notes, compare = false }) => {
    const problem = await findProblem('debugging', slug);
    const length = (await problem.starter()).split('\n').length;
    if (!Array.isArray(notes) || notes.length > 100 || !notes.every((n) => Number.isInteger(n?.line) && n.line >= 1 && n.line <= length && typeof n.text === 'string' && n.text.length <= 2000)) {
      throw new HttpError(400, 'notes must be a list of { line, text }');
    }
    const saved = store.update((data) => {
      const p = problemEntry(data, 'debugging', slug);
      p.lastAt = Date.now();
      p.notes = { list: notes.map(({ line, text }) => ({ line, text })), compared: compare === true };
      return p.notes;
    });
    return notesView(problem, saved);
  },
  'GET /api/:kind/:slug': async ({ kind, slug }) => {
    const problem = await findProblem(kind, slug);
    const data = store.read();
    const p = own(data[kind], slug);
    return {
      ...(kind === 'debugging' && { notes: await notesView(problem, p?.notes) }),
      // Reference code is only named, since showing it would give away an earlier stage.
      ...(kind === 'project' && { files: stageFiles(PROJECT, slug, acceptedCode(data)).map((f) => (f.from === 'reference' ? { ...f, code: null } : f)) }),
      lessons: await lessonsFor(kind, slug),
      ...problem.meta, ...problemProgress(p),
      description: await problem.description(), starter: await problem.starter(),
      draft: p?.draft ?? null, timer: customTimer(data, kind, slug),
      submissions: (p?.submissions ?? []).map(submissionSummary).reverse(),
    };
  },
  'GET /api/:kind/:slug/editorial': async ({ kind, slug }) => {
    const problem = await findProblem(kind, slug);
    const editorial = fileOr404(problem.editorial(), 'editorial');
    return { editorial: await (kind === 'drills' ? editorial.catch(() => '') : editorial), solution: await fileOr404(problem.solution(), 'solution') };
  },
  'GET /api/:kind/:slug/submissions/:id': async ({ kind, slug, id }) => {
    await findProblem(kind, slug);
    const s = own(store.read()[kind], slug)?.submissions.find((x) => String(x.id) === id);
    if (!s) throw new HttpError(404, 'No such submission');
    return s;
  },
  // `base` is the time of the draft this edit started from. A mismatch means another tab saved since.
  'PUT /api/:kind/:slug/draft': async ({ kind, slug }, { code, base = null, force = false }) => {
    checkCode(code);
    await findProblem(kind, slug);
    return store.update((data) => {
      const p = problemEntry(data, kind, slug);
      const current = p.draft?.at ?? null;
      if (force !== true && base !== current) throw new HttpError(409, 'This code was changed in another tab', { draft: p.draft ?? null });
      p.lastAt = Date.now();
      p.draft = { code, at: Math.max(p.lastAt, (current ?? 0) + 1) };
      return { at: p.draft.at };
    });
  },
  'GET /api/mocks': () => mocks.list(),
  'POST /api/mocks': (_, { kind }) => mocks.start(kind),
  'GET /api/mocks/:id': ({ id }) => mocks.get(id),
  'POST /api/mocks/:id/answer': ({ id }, body) => mocks.answer(id, body),
  'POST /api/mocks/:id/finish': ({ id }) => mocks.finish(id),
  'GET /api/interviews': () => interviews.list(),
  'POST /api/interviews': (_, { slug }) => interviews.start(slug),
  'GET /api/interviews/:id': ({ id }) => interviewView(interviews, id),
  'POST /api/interviews/:id/answer': ({ id }, body) => interviews.answer(id, body),
  'POST /api/interviews/:id/hint': ({ id }) => interviews.hint(id),
  'POST /api/interviews/:id/next': ({ id }, body) => interviews.next(id, body),
  'POST /api/interviews/:id/finish': ({ id }) => interviews.finish(id),
  'GET /api/puzzles': async () => {
    const [view, learn] = await Promise.all([puzzles.list(), content.lessons()]);
    return { ...view, interviews: view.interviews.map((p) => ({ ...p, know: knowView(p.know, learn) })) };
  },
  'POST /api/puzzles': (_, { slug, timed, claude }) => puzzles.start(slug, { timed, claude }),
  'GET /api/puzzles/:id': ({ id }) => interviewView(puzzles, id),
  'POST /api/puzzles/:id/answer': ({ id }, body) => puzzles.answer(id, body),
  'POST /api/puzzles/:id/hint': ({ id }) => puzzles.hint(id),
  'POST /api/puzzles/:id/clarify': ({ id }) => puzzles.clarify(id),
  'POST /api/puzzles/:id/prompt': ({ id }, body) => puzzles.prompt(id, body),
  'PUT /api/puzzles/:id/draft': ({ id }, { round, code }) => puzzles.draft(id, { round, code: checkCode(code) }),
  'POST /api/puzzles/:id/results': ({ id }, body) => puzzles.results(id, body),
  'POST /api/puzzles/:id/next': ({ id }, body) => puzzles.next(id, body),
  'POST /api/puzzles/:id/finish': ({ id }) => puzzles.finish(id),
  'GET /api/stories': () => stories.list(),
  'POST /api/stories': (_, body) => stories.create(body),
  'POST /api/stories/practice': (_, body) => stories.practise(body),
  'PUT /api/stories/:id': ({ id }, body) => stories.update(id, body),
  'DELETE /api/stories/:id': ({ id }) => stories.remove(id),
  'GET /api/real-interviews': () => realInterviews.list(),
  'POST /api/real-interviews': (_, body) => realInterviews.create(body),
  'POST /api/real-interviews/suggest': (_, body) => realInterviews.suggest(body),
  'PUT /api/real-interviews/:id': ({ id }, body) => realInterviews.update(id, body),
  'DELETE /api/real-interviews/:id': ({ id }) => realInterviews.remove(id),
  'GET /api/mcq': async () => {
    const { list, issues } = await content.questions();
    const data = store.read();
    return { questions: list.map((q) => questionView(q, own(data.mcq, q.id)?.attempts ?? [])), issues };
  },
  'POST /api/mcq/:id/answer': async ({ id }, { choice }) => {
    const q = await findQuestion(id);
    if (!Number.isInteger(choice) || choice < 0 || choice > 3) throw new HttpError(400, 'choice must be 0 to 3');
    const correct = q.options[choice].correct === true;
    const attempts = store.update((data) => {
      const m = own(data.mcq, id) ?? (data.mcq[id] = { attempts: [] });
      m.attempts.push({ at: Date.now(), choice, correct });
      return m.attempts;
    });
    return { correct, choice, attempts, ...answerView(q), lessons: await lessonsFor('questions', id), review: quickSchedule(attempts) };
  },
  'GET /api/mcq/:id/answer': async ({ id }) => {
    const q = await findQuestion(id);
    const attempts = own(store.read().mcq, id)?.attempts ?? [];
    if (!attempts.length) throw new HttpError(403, 'Answer this question first');
    return { attempts, ...answerView(q), lessons: await lessonsFor('questions', id) };
  },
  'GET /api/review': async () => {
    const [learn, { list: questions }, { list: drills }] = await Promise.all([content.lessons(), content.questions(), content.drills()]);
    const data = store.read();
    const attempts = (kind, id) => own(data[kind], id)?.attempts ?? [];
    const view = ({ id, question, options, unit }) => ({ id, question, options: options?.map((o) => o.text) ?? null, unit: unit ?? '', last: null });
    const { quick, drills: due, custom, ...counts } = plan([
      ...allLessons(learn).flatMap((l) => l.checks.map((c) => ({ type: 'check', source: c, lesson: { slug: l.slug, title: l.title }, schedule: quickSchedule(attempts('checks', c.id)) }))),
      ...questions.map((q) => ({ type: 'question', source: q, topic: q.topic, schedule: quickSchedule(attempts('mcq', q.id)) })),
      ...drills.map((d) => ({ type: 'drill', source: d, schedule: drillReview(data, d.slug) })),
      ...customEntries(data),
    ]);
    return {
      ...counts,
      quick: quick.map(({ source, schedule, ...item }) => ({ ...item, ...view(source), missed: schedule.missed })),
      drills: due.map(({ source: d }) => ({ slug: d.slug, title: d.title, summary: d.summary, difficulty: d.difficulty, estimatedMinutes: d.estimatedMinutes })),
      custom: custom.map((c) => c.item),
      waiting: (data.customReviews ?? []).filter((r) => !custom.some((c) => c.item === r)).sort((a, b) => a.due - b.due),
    };
  },
  // Every exercise on the site that can be given a timer.
  'GET /api/review/choices': async () => {
    const lists = await Promise.all([content.problems(), content.drills(), content.exercises(), content.stages()]);
    return { choices: lists.flatMap(({ list }, i) => list.map((m) => ({ kind: KINDS[i], slug: m.slug, title: m.title }))) };
  },
  'POST /api/review/custom': (_, body) => customReviews.add(body),
  'PUT /api/review/custom/:id': ({ id }, body) => customReviews.change(id, body),
  'DELETE /api/review/custom/:id': ({ id }) => customReviews.remove(id),
  'GET /api/progress': async () => ({ notice: store.read().notice ?? null, dataDir: DATA_DIR }),
  'POST /api/progress/dismiss-notice': async () => {
    store.update((data) => { delete data.notice; });
    return {};
  },
  'POST /api/progress/reset': async (_, { confirm }) => {
    if (confirm !== 'reset') throw new HttpError(400, 'Send {"confirm": "reset"}');
    return { backup: store.reset() };
  },
};
const compiled = Object.entries(routes).map(([key, handler]) => {
  const [method, pattern] = key.split(' ');
  return { method, parts: pattern.split('/'), handler };
});

function matchRoute(parts, url) {
  const segs = url.split('/');
  if (segs.length !== parts.length) return null;
  const params = {};
  for (let i = 0; i < parts.length; i++) {
    if (parts[i] === ':kind' && !KINDS.includes(segs[i])) return null;
    if (parts[i].startsWith(':')) params[parts[i].slice(1)] = segs[i];
    else if (parts[i] !== segs[i]) return null;
  }
  return params;
}

async function handle(req, res) {
  for (const [k, v] of Object.entries(HEADERS)) res.setHeader(k, v);
  guard(req);
  // Not decoded: every real path, slug and id is plain ASCII, and lookups are exact.
  const url = req.url.split('?')[0];
  if (!url.startsWith('/api/')) return serveStatic(req, res, url);

  const judge = matchRoute(['', 'api', ':kind', ':slug', 'judge'], url);
  if (judge && req.method === 'POST') return handleJudge(req, res, judge.kind, await findProblem(judge.kind, judge.slug));

  const interview = matchRoute(['', 'api', 'interviews', ':id', 'judge'], url);
  if (interview && req.method === 'POST') return handleInterviewJudge(req, res, interviews, interview.id);
  const puzzle = matchRoute(['', 'api', 'puzzles', ':id', 'judge'], url);
  if (puzzle && req.method === 'POST') return handleInterviewJudge(req, res, puzzles, puzzle.id);

  const matches = compiled.map((r) => ({ ...r, params: matchRoute(r.parts, url) })).filter((r) => r.params);
  const route = matches.find((r) => r.method === req.method);
  if (!route) throw new HttpError(matches.length || judge || interview || puzzle ? 405 : 404, matches.length || judge || interview || puzzle ? 'Method not allowed' : 'Not found');
  const body = req.method === 'GET' ? {} : await readJson(req, res);
  sendJson(res, 200, await route.handler(route.params, body));
}

const server = http.createServer((req, res) => {
  handle(req, res).catch((e) => {
    if (!(e instanceof HttpError)) console.error(e);
    if (res.headersSent) return void res.destroy();
    sendJson(res, e.status ?? 500, { error: e instanceof HttpError ? e.message : `Something went wrong: ${e.message}`, ...e.extra });
  });
});
server.on('error', (e) => {
  console.error(e.code === 'EADDRINUSE'
    ? `Port ${PORT} is already in use. The site may already be running at http://localhost:${PORT}, or set PORT to use another port.`
    : e.message);
  process.exit(1);
});
server.listen(PORT, '127.0.0.1', () => console.log(`Daemon is running at http://localhost:${PORT}\nPress Ctrl+C to stop.`));
