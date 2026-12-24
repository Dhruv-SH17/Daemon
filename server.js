// Local-only web server. It compiles and runs code it is sent, so `guard` must stop every request
// that didn't come from this site's own pages.
import crypto from 'node:crypto';
import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { runJudge } from './judge/index.js';
import { createContent } from './lib/content.js';
import { createStore } from './lib/store.js';

const ROOT = path.dirname(fileURLToPath(import.meta.url));
const PUBLIC = path.join(ROOT, 'public');
const PORT = Number(process.env.PORT || 4173);
const DATA_DIR = path.resolve(process.env.DATA_DIR || path.join(ROOT, 'data'));
const MAX_BODY = 512 * 1024;
const MAX_CODE = 200_000;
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
  '@codemirror/language': 'dist/index.js',
  '@codemirror/search': 'dist/index.js',
  '@codemirror/state': 'dist/index.js',
  '@codemirror/streamparser': 'dist/index.js',
  '@codemirror/view': 'dist/index.js',
  '@lezer/common': 'dist/index.js',
  '@lezer/cpp': 'dist/index.js',
  '@lezer/highlight': 'dist/index.js',
  '@lezer/lr': 'dist/index.js',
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
const PAGES = [/^\/$/, /^\/problems$/, /^\/problems\/[^/]+$/, /^\/questions$/, /^\/questions\/practise$/, /^\/wrong$/];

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

const own = (obj, key) => (Object.hasOwn(obj, key) ? obj[key] : undefined);
const problemEntry = (data, slug) => own(data.problems, slug) ?? (data.problems[slug] = { submissions: [] });

function problemProgress(p) {
  const subs = p?.submissions ?? [];
  return {
    status: subs.some((s) => s.status === 'accepted') ? 'solved' : p ? 'attempted' : 'new',
    lastAt: p?.lastAt ?? null,
    submissionCount: subs.length,
  };
}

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

// Adds the source of each failing test, so "tests.cpp:42" means something on the page.
function attachSources(result, testsSrc) {
  const lines = testsSrc.split('\n');
  for (const t of result.tests) {
    if (t.status === 'pass' || t.status === 'skipped') continue;
    const start = lines.findIndex((l) => /^\s*(SAMPLE|TEST|THREAD_TEST|PERF_TEST)\(/.test(l) && l.includes(`("${t.name}")`));
    if (start < 0) continue;
    const length = lines.slice(start).findIndex((l) => l.startsWith('}'));
    if (length > 0) t.source = { line: start + 1, code: lines.slice(start, start + length + 1).join('\n') };
  }
}

async function handleJudge(req, res, problem) {
  const { code, mode } = await readJson(req, res);
  checkCode(code);
  if (mode !== 'run' && mode !== 'submit') throw new HttpError(400, 'mode must be "run" or "submit"');
  const slug = problem.meta.slug;

  // Browsers give up on a silent connection after 5 minutes, so send spaces (valid before JSON) while waiting.
  // This fixes the HTTP status at 200, so a judge failure is reported as status "judge_error".
  res.writeHead(200, { 'Content-Type': 'application/json; charset=utf-8', 'Cache-Control': 'no-store' });
  res.write(' ');
  const heartbeat = setInterval(() => res.write(' '), 15_000);
  let result;
  try {
    result = await enqueue(() => withDeadline(runJudge({ problemDir: problem.dir, code, mode })), () => res.destroyed);
    if (!result) return;
    attachSources(result, await problem.tests());
  } catch (e) {
    console.error(e.message);
    return void res.end(JSON.stringify({ status: 'judge_error', message: e.message, tests: [] }));
  } finally {
    clearInterval(heartbeat);
  }

  try {
    store.update((data) => {
      const p = problemEntry(data, slug);
      p.lastAt = Date.now();
      if (mode !== 'submit') return;
      const s = {
        id: (p.submissions.at(-1)?.id ?? 0) + 1, at: p.lastAt, status: result.status,
        passed: result.tests.filter((t) => t.status === 'pass').length, total: result.tests.length,
        code, result: compactResult(result),
      };
      p.submissions.push(s);
      result.submission = submissionSummary(s);
    });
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

async function findProblem(slug) {
  const p = await content.problem(slug);
  if (!p) throw new HttpError(404, 'No such problem, or its files are incomplete');
  return p;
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
  'GET /api/problems/:slug': async ({ slug }) => {
    const problem = await findProblem(slug);
    const p = own(store.read().problems, slug);
    return {
      ...problem.meta, ...problemProgress(p),
      description: await problem.description(), starter: await problem.starter(),
      draft: p?.draft ?? null,
      submissions: (p?.submissions ?? []).map(submissionSummary).reverse(),
    };
  },
  'GET /api/problems/:slug/editorial': async ({ slug }) => {
    const problem = await findProblem(slug);
    return { editorial: await fileOr404(problem.editorial(), 'editorial'), solution: await fileOr404(problem.solution(), 'solution') };
  },
  'GET /api/problems/:slug/submissions/:id': async ({ slug, id }) => {
    await findProblem(slug);
    const s = own(store.read().problems, slug)?.submissions.find((x) => String(x.id) === id);
    if (!s) throw new HttpError(404, 'No such submission');
    return s;
  },
  // `base` is the time of the draft this edit started from. A mismatch means another tab saved since.
  'PUT /api/problems/:slug/draft': async ({ slug }, { code, base = null, force = false }) => {
    checkCode(code);
    await findProblem(slug);
    return store.update((data) => {
      const p = problemEntry(data, slug);
      const current = p.draft?.at ?? null;
      if (force !== true && base !== current) throw new HttpError(409, 'This code was changed in another tab', { draft: p.draft ?? null });
      p.lastAt = Date.now();
      p.draft = { code, at: Math.max(p.lastAt, (current ?? 0) + 1) };
      return { at: p.draft.at };
    });
  },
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
    return { correct, choice, attempts, ...answerView(q) };
  },
  'GET /api/mcq/:id/answer': async ({ id }) => {
    const q = await findQuestion(id);
    const attempts = own(store.read().mcq, id)?.attempts ?? [];
    if (!attempts.length) throw new HttpError(403, 'Answer this question first');
    return { attempts, ...answerView(q) };
  },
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

  const judge = matchRoute(['', 'api', 'problems', ':slug', 'judge'], url);
  if (judge && req.method === 'POST') return handleJudge(req, res, await findProblem(judge.slug));

  const matches = compiled.map((r) => ({ ...r, params: matchRoute(r.parts, url) })).filter((r) => r.params);
  const route = matches.find((r) => r.method === req.method);
  if (!route) throw new HttpError(matches.length || judge ? 405 : 404, matches.length || judge ? 'Method not allowed' : 'Not found');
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
