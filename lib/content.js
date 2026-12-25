// Reads problems/, drills/, debugging/, project/, learn/ and mcq/ on every request, so edits appear on reload.
// Anything unfinished or malformed is left out and listed in `issues`.
import fs from 'node:fs/promises';
import path from 'node:path';
import { findingsIssue } from './findings.js';
import { pathStages } from './path.js';

// Topics that mcq/ and problems/ name differently, combined so the dashboard shows each one once.
const SAME_TOPIC = { 'os-linux': 'os', 'trading-quant': 'trading' };
const EXTENSIONS = { cpp: 'hpp', python: 'py', sql: 'sql' }; // of the starter and the solution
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
  const MCQ = path.join(root, 'mcq');
  const LEARN = path.join(root, 'learn');
  const problemSet = folderSet('problems');
  const drillSet = folderSet('drills');
  const stageSet = folderSet('project');
  const debuggingSet = folderSet('debugging');

  // problems/, drills/, debugging/ and the stages in project/ share a format. A drill's editorial is optional.
  // The files that hold code end in .py for a Python problem, and .sql for one in SQL.
  function folderSet(name) {
    const BASE = path.join(root, name);

    // `slug` must come from the folder listing, never straight from a request.
    async function loadMeta(slug) {
      const m = JSON.parse(await read(BASE, slug, 'meta.json'));
      const has = (f) => fs.access(path.join(BASE, slug, f)).then(() => true, () => false);
      const language = !(await has('tests.py')) ? 'cpp' : (await has('starter.sql')) ? 'sql' : 'python';
      const starterFile = `starter.${EXTENSIONS[language]}`;
      for (const f of ['description.md', starterFile, ...(language === 'cpp' ? ['tests.cpp'] : [])]) await fs.access(path.join(BASE, slug, f));
      if (name === 'debugging') {
        const [findings, starter] = await Promise.all([read(BASE, slug, 'findings.json').then(JSON.parse), read(BASE, slug, starterFile)]);
        const issue = findingsIssue(findings, starter.split('\n').length);
        if (issue) throw new Error(issue);
      }
      if (!isText(m.title)) throw new Error('meta.json has no title');
      if (!DIFFICULTIES.includes(m.difficulty)) throw new Error('meta.json has no valid difficulty');
      return {
        slug,
        title: m.title,
        language,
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

    const slugs = async () => (await entries(BASE)).filter((e) => e.isDirectory()).map((e) => e.name);

    async function list() {
      const issues = [];
      const found = await Promise.all((await slugs()).map((slug) =>
        loadMeta(slug).catch((e) => { issues.push(`${name}/${slug}: ${e.code === 'ENOENT' ? `${path.basename(e.path)} is missing` : e.message}`); })));
      return { list: found.filter(Boolean).sort((a, b) => a.order - b.order || a.title.localeCompare(b.title)), issues };
    }

    // Returns null unless `slug` exactly matches a real problem folder.
    async function get(slug) {
      if (!(await slugs()).includes(slug)) return null;
      const meta = await loadMeta(slug).catch(() => null);
      if (!meta) return null;
      const dir = path.join(BASE, slug);
      const code = EXTENSIONS[meta.language];
      return {
        meta,
        dir,
        description: () => read(dir, 'description.md'),
        starter: () => read(dir, `starter.${code}`),
        tests: () => read(dir, meta.language === 'cpp' ? 'tests.cpp' : 'tests.py'),
        findings: () => read(dir, 'findings.json').then(JSON.parse),
        editorial: () => read(dir, 'editorial.md'),
        solution: () => read(dir, `solution.${code}`),
      };
    }

    return { list, get };
  }

  // A check is multiple choice (2 to 4 options) or has a numeric `answer`.
  function checkIssue(c, seen) {
    if (!isText(c?.id) || !/^[a-z0-9][\w.-]*$/i.test(c.id)) return 'a check has no valid id';
    if (seen.has(c.id)) return `check ${c.id} is used twice`;
    if (![c.question, c.explanation].every(isText)) return `${c.id} is missing its question or explanation`;
    if (Number.isFinite(c.answer)) return null;
    if (!Array.isArray(c.options) || c.options.length < 2 || c.options.length > 4 || !c.options.every((o) => isText(o?.text))) return `${c.id} needs a numeric answer or 2 to 4 options`;
    return c.options.filter((o) => o.correct === true).length === 1 ? null : `${c.id} needs exactly one correct option`;
  }

  // Tracks in order, each with its lessons. learn/tracks.json decides which lessons exist.
  async function lessons() {
    const issues = [];
    const seen = new Set();
    let tracks = [];
    try {
      tracks = JSON.parse(await read(LEARN, 'tracks.json'));
    } catch (e) {
      if (e.code !== 'ENOENT') issues.push(`learn/tracks.json: ${e.message}`);
    }
    const folders = new Set((await entries(LEARN)).filter((e) => e.isDirectory()).map((e) => e.name));
    async function loadLesson(slug) {
      try {
        if (!folders.has(slug)) throw new Error('the lesson has not been written');
        const [m, text, checks] = await Promise.all([
          read(LEARN, slug, 'meta.json').then(JSON.parse), read(LEARN, slug, 'lesson.md'), read(LEARN, slug, 'checks.json').then(JSON.parse)]);
        if (!isText(m.title)) throw new Error('meta.json has no title');
        if (!Array.isArray(checks)) throw new Error('checks.json is not a JSON array');
        return {
          slug, title: m.title, summary: isText(m.summary) ? m.summary : '', minutes: Number.isFinite(m.minutes) ? m.minutes : null,
          drills: strings(m.drills), problems: strings(m.problems), questions: strings(m.questions), text, checks,
        };
      } catch (e) {
        issues.push(`learn/${slug}: ${e.message}`);
        return null;
      }
    }
    const loaded = await Promise.all(tracks.map(async (t) => ({
      id: t.id, title: t.title, summary: t.summary ?? '', lessons: (await Promise.all(strings(t.lessons).map(loadLesson))).filter(Boolean),
    })));
    for (const lesson of loaded.flatMap((t) => t.lessons)) {
      lesson.checks = lesson.checks.filter((c) => {
        const issue = checkIssue(c, seen);
        if (issue) issues.push(`learn/${lesson.slug}: ${issue}`); else seen.add(c.id);
        return !issue;
      });
    }
    // learn/path.json puts the same lessons in the order to study them. Without it, the tracks are that order.
    let stages = loaded, interviews = [], needs = {}, priority = [], larger = [];
    try {
      const route = JSON.parse(await read(LEARN, 'path.json'));
      stages = pathStages(route, loaded.flatMap((t) => t.lessons));
      ({ interviews = [], needs = {}, priority = [], larger = [] } = route);
    } catch (e) {
      if (e.code !== 'ENOENT') issues.push(`learn/path.json: ${e.message}`);
    }
    return { tracks: loaded.filter((t) => t.lessons.length), stages: stages.filter((s) => s.lessons.length), interviews, needs, priority, larger, issues };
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

  return { problems: problemSet.list, problem: problemSet.get, drills: drillSet.list, drill: drillSet.get, stages: stageSet.list, stage: stageSet.get, exercises: debuggingSet.list, exercise: debuggingSet.get, lessons, questions };
}
