// Reads problems/ and mcq/ on every request, so edits appear on reload.
// Anything unfinished or malformed is left out and listed in `issues`.
import fs from 'node:fs/promises';
import path from 'node:path';

// Topics that mcq/ and problems/ name differently, combined so the dashboard shows each one once.
const SAME_TOPIC = { 'os-linux': 'os', 'trading-quant': 'trading' };
const DIFFICULTIES = ['easy', 'medium', 'hard'];
const isText = (v) => typeof v === 'string' && v.trim() !== '';
const strings = (v) => (Array.isArray(v) ? v.filter(isText) : []);
const read = async (...p) => (await fs.readFile(path.join(...p), 'utf8')).replace(/^\uFEFF/, '').replaceAll('\r\n', '\n');

async function entries(dir) {
  try {
    return await fs.readdir(dir, { withFileTypes: true });
  } catch (e) {
    if (e.code === 'ENOENT') return [];
    throw e;
  }
}

export function createContent(root) {
  const PROBLEMS = path.join(root, 'problems');
  const MCQ = path.join(root, 'mcq');

  // `slug` must come from the folder listing, never straight from a request.
  async function loadMeta(slug) {
    const m = JSON.parse(await read(PROBLEMS, slug, 'meta.json'));
    for (const f of ['description.md', 'starter.hpp', 'tests.cpp']) await fs.access(path.join(PROBLEMS, slug, f));
    if (!isText(m.title)) throw new Error('meta.json has no title');
    if (!DIFFICULTIES.includes(m.difficulty)) throw new Error('meta.json has no valid difficulty');
    return {
      slug,
      title: m.title,
      difficulty: m.difficulty,
      order: Number.isFinite(m.order) ? m.order : 999,
      topics: strings(m.topics),
      summary: isText(m.summary) ? m.summary : '',
      estimatedMinutes: Number.isFinite(m.estimatedMinutes) ? m.estimatedMinutes : null,
      hints: strings(m.hints),
      related: (Array.isArray(m.related) ? m.related : [])
        .filter((r) => isText(r?.title) && /^https?:\/\//i.test(r?.url)),
    };
  }

  const slugs = async () => (await entries(PROBLEMS)).filter((e) => e.isDirectory()).map((e) => e.name);

  async function problems() {
    const issues = [];
    const list = await Promise.all((await slugs()).map((slug) =>
      loadMeta(slug).catch((e) => { issues.push(`problems/${slug}: ${e.code === 'ENOENT' ? `${path.basename(e.path)} is missing` : e.message}`); })));
    return { list: list.filter(Boolean).sort((a, b) => a.order - b.order || a.title.localeCompare(b.title)), issues };
  }

  // Returns null unless `slug` exactly matches a real problem folder.
  async function problem(slug) {
    if (!(await slugs()).includes(slug)) return null;
    const meta = await loadMeta(slug).catch(() => null);
    if (!meta) return null;
    const dir = path.join(PROBLEMS, slug);
    return {
      meta,
      dir,
      description: () => read(dir, 'description.md'),
      starter: () => read(dir, 'starter.hpp'),
      tests: () => read(dir, 'tests.cpp'),
      editorial: () => read(dir, 'editorial.md'),
      solution: () => read(dir, 'solution.hpp'),
    };
  }

  function checkQuestion(q, seen) {
    if (!isText(q?.id) || !/^[a-z0-9][\w.-]*$/i.test(q.id)) return 'a question has no valid id';
    if (seen.has(q.id)) return `${q.id} is used twice`;
    if (![q.topic, q.question, q.explanation].every(isText)) return `${q.id} is missing its topic, question or explanation`;
    if (!DIFFICULTIES.includes(q.difficulty)) return `${q.id} has no valid difficulty`;
    if (!Array.isArray(q.options) || q.options.length !== 4 || !q.options.every((o) => isText(o?.text))) return `${q.id} needs 4 options`;
    if (q.options.filter((o) => o.correct === true).length !== 1) return `${q.id} needs exactly one correct option`;
    return null;
  }

  async function questions() {
    const issues = [];
    const list = [];
    const seen = new Set();
    const files = (await entries(MCQ)).filter((e) => e.isFile() && e.name.endsWith('.json')).map((e) => e.name).sort();
    for (const f of files) {
      let qs;
      try {
        qs = JSON.parse(await read(MCQ, f));
        if (!Array.isArray(qs)) throw new Error('not a JSON array');
      } catch (e) {
        issues.push(`mcq/${f}: ${e.message}`);
        continue;
      }
      for (const q of qs) {
        const issue = checkQuestion(q, seen);
        if (issue) { issues.push(`mcq/${f}: ${issue}`); continue; }
        seen.add(q.id);
        list.push({ ...q, topic: SAME_TOPIC[q.topic] ?? q.topic });
      }
    }
    return { list, issues };
  }

  return { problems, problem, questions };
}
