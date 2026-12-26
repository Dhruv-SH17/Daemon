// Interviews whose requirements change. Each is a folder, interviews/<slug>/, with a folder per round: 1/, 2/ and so on.
// Rounds are revealed one at a time, and the code carries over from one to the next.
// Attempts are saved in progress.json as { id, slug, startedAt, minutes, finishedAt,
//   rounds: [{ startedAt, endedAt?, answer, hints, submissions, code?, solved, given }] }.
// `given` means the round before wasn't solved, so this one started from its reference solution.
// Puzzles, puzzles/<slug>/, are the same, but their prompts are vague. meta.json says what to `know` first, and each round has
// what the interviewer would `clarify` if asked. They can be taken without a clock, which saves `minutes` as null, and each
// round also has `asked`, the `draft` saved while typing, and `failing`, the tests that the last submission failed.
// `results` is what Claude wrote about the attempt, if it gave the interview.
import fs from 'node:fs/promises';
import path from 'node:path';
import { interviewerPrompt, readResults, RULE, script, verdict } from './claude-interview.js';

const isText = (v) => typeof v === 'string' && v.trim() !== '';
const read = async (...p) => (await fs.readFile(path.join(...p), 'utf8')).replace(/^\uFEFF/, '').replaceAll('\r\n', '\n');
const json = async (...p) => JSON.parse(await read(...p));
const deadline = (a) => (a.minutes === null ? Infinity : a.startedAt + a.minutes * 60_000);
export const MAX_ANSWER = 5000;
const CLAUDE_EXTRA = 10; // minutes to paste the prompt, talk more, and ask questions at the end

// Loads one interview, or one puzzle, and checks that it's complete. Throws if it isn't.
export async function loadInterview(dir, { puzzle = false } = {}) {
  const meta = await json(dir, 'meta.json');
  if (!isText(meta.title) || !isText(meta.summary)) throw new Error('meta.json needs a title and a summary');
  if (puzzle && (!Array.isArray(meta.know) || !meta.know.length || !meta.know.every((k) => isText(k?.what) && (k.lessons ?? []).every(isText)))) throw new Error('meta.json needs "know", a list of { what, lessons }');
  const numbers = (await fs.readdir(dir, { withFileTypes: true })).filter((e) => e.isDirectory() && /^\d+$/.test(e.name)).map((e) => Number(e.name)).sort((a, b) => a - b);
  if (numbers.length < 2 || numbers.some((n, i) => n !== i + 1)) throw new Error('needs two or more rounds, in folders 1, 2 and so on');
  const rounds = await Promise.all(numbers.map(async (n) => {
    const at = path.join(dir, String(n));
    const m = await json(at, 'meta.json');
    if (!isText(m.title) || !(m.minutes > 0)) throw new Error(`${n}/meta.json needs a title and minutes`);
    if (!isText(m.ask) || !Array.isArray(m.points) || !m.points.length || !m.points.every(isText)) throw new Error(`${n}/meta.json needs a question in "ask", and what a good answer covers in "points"`);
    if (puzzle && (!Array.isArray(m.clarify) || !m.clarify.length || !m.clarify.every((c) => isText(c?.q) && isText(c?.a)))) throw new Error(`${n}/meta.json needs "clarify", a list of { q, a }`);
    for (const f of ['tests.cpp', 'solution.hpp', 'editorial.md']) await fs.access(path.join(at, f));
    return { dir: at, title: m.title, minutes: m.minutes, ask: m.ask, points: m.points, hints: (m.hints ?? []).filter(isText), lessons: (m.lessons ?? []).filter(isText), ...(puzzle && { clarify: m.clarify }), prompt: await read(at, 'prompt.md') };
  }));
  return {
    title: meta.title, summary: meta.summary, order: meta.order ?? 999, topics: (meta.topics ?? []).filter(isText), rounds,
    ...(puzzle && { know: meta.know.map((k) => ({ what: k.what, lessons: k.lessons ?? [] })) }),
    minutes: rounds.reduce((sum, r) => sum + r.minutes, 0), starter: await read(dir, '1', 'starter.hpp'),
  };
}

// `key` is where attempts are saved.
export function createInterviews({ dir, store, fail, now = Date.now, puzzle = false, key = puzzle ? 'puzzles' : 'interviews' }) {
  const noun = puzzle ? 'puzzle' : 'interview';
  async function library() {
    const issues = [];
    const folders = await fs.readdir(dir, { withFileTypes: true }).catch((e) => { if (e.code === 'ENOENT') return []; throw e; });
    const all = await Promise.all(folders.filter((e) => e.isDirectory()).map(async ({ name: slug }) => {
      try {
        return { slug, ...await loadInterview(path.join(dir, slug), { puzzle }) };
      } catch (e) {
        issues.push(`${key}/${slug}: ${e.code === 'ENOENT' ? `${path.relative(path.join(dir, slug), e.path)} is missing` : e.message}`);
        return null;
      }
    }));
    return { list: all.filter(Boolean).sort((a, b) => a.order - b.order), issues };
  }

  const byId = (data, id) => (data[key] ?? []).find((a) => String(a.id) === String(id)) ?? fail(404, `No such ${noun}`);
  const isOver = (a) => Boolean(a.finishedAt) || now() >= deadline(a);
  const source = async (a) => (await library()).list.find((i) => i.slug === a.slug) ?? fail(404, `The files for this ${noun} are missing or incomplete`);

  function finish(a) {
    a.finishedAt ??= Math.min(now(), deadline(a));
    a.rounds.at(-1).endedAt ??= a.finishedAt;
  }
  // Changes the current round of an interview that's still going.
  const change = (id, fn) => store.update((data) => {
    const a = byId(data, id);
    if (isOver(a)) fail(409, "Time's up");
    return fn(a, a.rounds.at(-1));
  });

  const summary = (a, title) => ({
    id: a.id, slug: a.slug, title: title ?? a.slug, startedAt: a.startedAt, minutes: a.minutes, deadline: a.minutes === null ? null : deadline(a),
    finishedAt: a.finishedAt ?? (isOver(a) ? deadline(a) : null), reached: a.rounds.length, solved: a.rounds.filter((r) => r.solved).length,
    ...(puzzle && { passed: a.results ? judged(a).passed : null }),
  });

  const judged = (a) => verdict(a.results, a.rounds.map((r) => r.solved));
  const secretScript = async (interview) => script(interview, await Promise.all(interview.rounds.map(async (r) => ({ editorial: await read(r.dir, 'editorial.md'), solution: await read(r.dir, 'solution.hpp') }))));

  // The code that the last round starts from.
  function startingCode(a, interview) {
    const last = a.rounds.at(-1);
    if (a.rounds.length === 1) return interview.starter;
    return last.given ? read(interview.rounds[a.rounds.length - 2].dir, 'solution.hpp') : a.rounds.at(-2).code;
  }

  return {
    async list() {
      const { list, issues } = await library();
      const attempts = (store.read()[key] ?? []).map((a) => summary(a, list.find((i) => i.slug === a.slug)?.title));
      return { // the number of rounds stays hidden, as it would be in an interview
        interviews: list.map(({ slug, title, summary: text, topics, minutes, know }) => ({ slug, title, summary: text, topics, minutes, ...(know && { know }) })),
        attempts: attempts.reverse(), issues,
      };
    },

    // Only a puzzle can be taken without a clock, and several can be open at once if they're different.
    async start(slug, { timed = true, claude = false } = {}) {
      const interview = (await library()).list.find((i) => i.slug === slug) ?? fail(404, `No such ${noun}, or its files are incomplete`);
      return store.update((data) => {
        const all = data[key] ??= [];
        if (all.some((a) => !isOver(a) && (!puzzle || a.slug === slug))) fail(409, `Finish the ${noun} in progress first`);
        const attempt = { id: (all.at(-1)?.id ?? 0) + 1, slug, startedAt: now(), minutes: puzzle && timed === false ? null : interview.minutes + (puzzle && claude === true ? CLAUDE_EXTRA : 0), rounds: [newRound(false)] };
        all.push(attempt);
        return { id: attempt.id };
      });
    },

    async get(id) {
      const a = byId(store.read(), id);
      const interview = await source(a);
      const over = isOver(a);
      const rounds = await Promise.all(a.rounds.map(async (r, i) => {
        const s = interview.rounds[i];
        if (!s) return null; // the interview has been shortened since
        return {
          title: s.title, prompt: s.prompt, ask: s.ask, minutes: s.minutes, answer: r.answer, solved: r.solved, given: r.given,
          startedAt: r.startedAt, endedAt: r.endedAt ?? (over ? deadline(a) : null), submissions: r.submissions,
          hints: s.hints.slice(0, r.hints), hintsLeft: Math.max(0, s.hints.length - r.hints),
          ...(puzzle && { asked: Boolean(r.asked), clarify: r.asked || over ? s.clarify : null }),
          ...(over && { points: s.points, code: r.code ?? null, solution: await read(s.dir, 'solution.hpp'), editorial: await read(s.dir, 'editorial.md'), lessons: s.lessons }),
        };
      }));
      return {
        ...summary(a, interview.title), rounds: rounds.filter(Boolean), last: a.rounds.length >= interview.rounds.length, ...(puzzle && { know: interview.know, rule: RULE, results: a.results ? { ...a.results, ...judged(a) } : null }),
        ...(over ? { unreached: Math.max(0, interview.rounds.length - a.rounds.length) } : { code: await startingCode(a, interview) }),
      };
    },

    async answer(id, { round, answer }) {
      if (typeof answer !== 'string' || answer.length > MAX_ANSWER) fail(400, `An answer is limited to ${MAX_ANSWER} characters`);
      return change(id, (a) => {
        const r = Number.isInteger(round) ? a.rounds[round] : undefined;
        if (!r) fail(400, 'No such round');
        r.answer = answer;
        return {};
      });
    },

    async hint(id) {
      const interview = await source(byId(store.read(), id));
      return change(id, (a, r) => {
        const { hints } = interview.rounds[a.rounds.length - 1];
        r.hints = Math.min(hints.length, r.hints + 1);
        return { hints: hints.slice(0, r.hints), hintsLeft: hints.length - r.hints };
      });
    },

    // What the interviewer says when asked about the parts of a puzzle that the prompt leaves open.
    async clarify(id) {
      const interview = await source(byId(store.read(), id));
      return change(id, (a, r) => {
        r.asked = true;
        return { clarify: interview.rounds[a.rounds.length - 1].clarify };
      });
    },

    // The prompt that makes Claude the interviewer. The full one includes the script, so it gives everything away.
    async prompt(id, { full = false } = {}) {
      const a = byId(store.read(), id), interview = await source(a);
      return { prompt: interviewerPrompt({ slug: a.slug, title: interview.title, id: a.id, minutes: a.minutes, aim: interview.minutes, secret: full === true ? await secretScript(interview) : null }) };
    },

    // What Claude reads as the interviewer.
    script: async (id) => secretScript(await source(byId(store.read(), id))),
    async code(id) {
      const a = byId(store.read(), id), interview = await source(a), r = a.rounds.at(-1), sent = r.submissions.at(-1) ?? null;
      const draft = r.draft && r.draft.at > (sent?.at ?? 0) ? r.draft : null;
      return {
        title: interview.title, part: a.rounds.length, partTitle: interview.rounds[a.rounds.length - 1].title, over: isOver(a),
        minutesLeft: a.minutes === null || isOver(a) ? null : Math.ceil((deadline(a) - now()) / 60_000), answer: r.answer, solved: r.solved,
        code: draft?.code ?? r.sentCode ?? await startingCode(a, interview), at: draft?.at ?? sent?.at ?? null, started: Boolean(draft || sent),
        sent, failing: r.failing ?? [], changedSince: Boolean(draft && sent && draft.code !== r.sentCode),
      };
    },

    // Keeps the code as it's typed, so that Claude can read it.
    async draft(id, { round, code }) {
      return change(id, (a, r) => {
        if (round !== a.rounds.length - 1) fail(409, 'This part has ended');
        r.draft = { code, at: now() };
        return {};
      });
    },

    // Saves what Claude wrote about a finished attempt. Pasting again replaces it.
    async results(id, { text }) {
      const interview = await source(byId(store.read(), id));
      return store.update((data) => {
        const a = byId(data, id);
        if (!isOver(a)) fail(409, `End the ${noun} first`);
        try {
          a.results = readResults(text, { slug: a.slug, id: a.id, parts: interview.rounds.length });
        } catch (e) {
          fail(400, e.message);
        }
        return {};
      });
    },

    // Ends the round, solved or not, and starts the next. `round` stops a repeated request from skipping one.
    async next(id, { round }) {
      const interview = await source(byId(store.read(), id));
      return change(id, (a, r) => {
        if (round !== a.rounds.length - 1) fail(409, 'This interview has already moved on');
        r.endedAt = now();
        if (a.rounds.length >= interview.rounds.length) finish(a);
        else a.rounds.push(newRound(!r.solved));
        return {};
      });
    },

    async finish(id) {
      store.update((data) => finish(byId(data, id)));
      return {};
    },

    // What to judge a submission against. The round is fixed here, so moving on while it's judged can't confuse the two.
    async judging(id) {
      const a = byId(store.read(), id);
      if (isOver(a)) fail(409, "Time's up");
      const round = a.rounds.length - 1;
      const { dir: problemDir } = (await source(a)).rounds[round];
      return { round, problemDir, tests: () => read(problemDir, 'tests.cpp') };
    },

    // Saves a submission. `at` is when it was sent. Returns false if that was too late to count.
    record(data, id, round, { at, code, status, passed, total, failing }) {
      const a = byId(data, id);
      const r = a.rounds[round];
      if (at > (r.endedAt ?? deadline(a))) return false;
      r.submissions.push({ at, status, passed, total });
      if (puzzle) Object.assign(r, { sentCode: code, failing: failing ?? [] });
      if (status === 'accepted' || !r.solved) r.code = code;
      r.solved ||= status === 'accepted';
      return true;
    },
  };

  function newRound(given) {
    return { startedAt: now(), answer: '', hints: 0, submissions: [], solved: false, given };
  }
}
