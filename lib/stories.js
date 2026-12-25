// Stories for behavioural interviews, and timed practice at telling them. The questions are in behavioural/questions.json.
import fs from 'node:fs/promises';

const PARTS = ['situation', 'action', 'result', 'lesson'];
const LIMITS = { title: 120, situation: 3000, action: 6000, result: 3000, lesson: 3000 };
const WORDS_PER_MINUTE = 140; // a calm speaking pace
const isText = (v) => typeof v === 'string' && v.trim() !== '';

export const wordCount = (text) => text.split(/\s+/).filter(Boolean).length;
export const speakingSeconds = (story) => Math.round((PARTS.reduce((n, p) => n + wordCount(story[p]), 0) / WORDS_PER_MINUTE) * 60);

// Returns what's wrong with the question file, or null.
export function questionsIssue({ themes, questions } = {}) {
  if (!Array.isArray(themes) || !themes.length || !themes.every((t) => isText(t?.id) && isText(t.title) && isText(t.summary))) return 'themes need an id, a title and a summary';
  if (!Array.isArray(questions) || !questions.length) return 'there are no questions';
  const ids = new Set(themes.map((t) => t.id)), seen = new Set();
  for (const q of questions) {
    if (!isText(q?.id) || seen.has(q.id)) return `question ${q?.id} has a missing or repeated id`;
    seen.add(q.id);
    if (!ids.has(q.theme)) return `${q.id} has no such theme: ${q.theme}`;
    if (!isText(q.question) || !Array.isArray(q.points) || q.points.length < 2 || !q.points.every(isText) || !isText(q.avoid)) return `${q.id} needs a question, 2 or more points and something to avoid`;
  }
  return null;
}

// The question to practise next: least practised, then lowest rated last time, then longest ago. `skip` is the one just shown.
export function nextQuestion(questions, practice, skip) {
  const history = new Map(questions.map((q) => [q.id, []]));
  for (const p of practice) history.get(p.question)?.push(p);
  const rank = ({ id }) => {
    const past = history.get(id), last = past.at(-1);
    return [id === skip ? 1 : 0, Math.min(past.length, 1), last?.rating ?? 0, past.length, last?.at ?? 0];
  };
  const before = (a, b) => { const i = a.findIndex((x, k) => x !== b[k]); return i >= 0 && a[i] < b[i]; };
  return questions.reduce((best, q) => (before(rank(q), rank(best)) ? q : best));
}

export function createStories({ file, store, fail }) {
  async function content() {
    const all = JSON.parse(await fs.readFile(file, 'utf8'));
    const issue = questionsIssue(all);
    if (issue) throw new Error(`${file}: ${issue}`);
    return all;
  }
  const saved = (data) => (data.stories ??= { list: [], practice: [] });
  const find = (s, id) => s.list.find((x) => String(x.id) === String(id)) ?? fail(404, 'No such story');

  function checkStory(body, themes) {
    if (!isText(body.title)) fail(400, 'Give the story a title');
    for (const [k, limit] of Object.entries(LIMITS)) {
      if (typeof body[k] !== 'string') fail(400, `${k} must be text`);
      if (body[k].length > limit) fail(400, `${k} is limited to ${limit} characters`);
    }
    if (!Array.isArray(body.themes) || !body.themes.every((t) => themes.some((x) => x.id === t))) fail(400, 'themes must be a list of theme ids');
    return { title: body.title.trim(), ...Object.fromEntries(PARTS.map((p) => [p, body[p].trim()])), themes: [...new Set(body.themes)] };
  }
  const view = (s) => ({ ...s, seconds: speakingSeconds(s) });

  return {
    async list() {
      const { themes, questions } = await content();
      const { list, practice } = saved(store.read());
      return { themes, questions, stories: list.map(view), practice, next: nextQuestion(questions, practice, practice.at(-1)?.question).id };
    },
    async create(body) {
      const story = checkStory(body, (await content()).themes);
      return store.update((data) => {
        const s = saved(data);
        const added = { id: (s.lastId = (s.lastId ?? 0) + 1), ...story, updatedAt: Date.now() };
        s.list.push(added);
        return view(added);
      });
    },
    // `base` is the time of the version this edit started from. A mismatch means another tab saved since.
    async update(id, body) {
      const story = checkStory(body, (await content()).themes);
      return store.update((data) => {
        const old = find(saved(data), id);
        if (body.base !== old.updatedAt) fail(409, 'This story was changed in another tab. Copy your text, then reload the page.');
        return view(Object.assign(old, story, { updatedAt: Math.max(Date.now(), old.updatedAt + 1) }));
      });
    },
    // Practice that used the story is kept.
    remove(id) {
      return store.update((data) => {
        const s = saved(data);
        s.list.splice(s.list.indexOf(find(s, id)), 1);
        return {};
      });
    },
    async practise({ question, story = null, seconds, rating, note = '' }) {
      if (!(await content()).questions.some((q) => q.id === question)) fail(400, 'No such question');
      if (!Number.isInteger(seconds) || seconds < 0 || seconds > 3600) fail(400, 'seconds must be 0 to 3600');
      if (![1, 2, 3].includes(rating)) fail(400, 'rating must be 1, 2 or 3');
      if (typeof note !== 'string' || note.length > 2000) fail(400, 'note is limited to 2000 characters');
      return store.update((data) => {
        const s = saved(data);
        if (story !== null) find(s, story);
        s.practice.push({ at: Date.now(), question, story, seconds, rating, note: note.trim() });
        return {};
      });
    },
  };
}
