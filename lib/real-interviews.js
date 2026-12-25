// A log of the user's real interviews: what they were asked, how it went, and which lessons cover it.
import { isDeepStrictEqual } from 'node:util';
import { daysAfter } from './review.js';
import { dayFrom } from './study-plan.js';

export const RESULTS = ['well', 'partly', 'badly'];
const LIMITS = { firm: 100, round: 100, notes: 5000, questions: 40, text: 2000, note: 1000, lessons: 20 };
const isText = (v) => typeof v === 'string' && v.trim() !== '';

// How often each lesson came up in real interviews, and how that went: Map of slug to { times, badly, partly, well }.
export function cameUp(data) {
  const found = new Map();
  for (const q of (data.realInterviews ?? []).flatMap((i) => i.questions)) {
    for (const slug of new Set(q.lessons)) {
      const n = found.get(slug) ?? { times: 0, badly: 0, partly: 0, well: 0 };
      n.times++;
      n[q.result]++;
      found.set(slug, n);
    }
  }
  return found;
}

// Newest first. Two on the same day are in the order they were added, latest first.
export const newestFirst = (list = []) => [...list].sort((a, b) => b.date.localeCompare(a.date) || b.id - a.id);

// ---------- Suggesting lessons ----------

// Words that say nothing about the topic of an interview question.
const COMMON = new Set(`a about all also an and any are as ask asked at be been best between but by can code could describe did difference do does each every example explain find first
for from function get give given has have how i if implement in into is it its kind let like make many me mean might more most my need no not of on one or other our out over return
say should show so some tell than that the their them then there these they thing this to two up use using very want was way we well were what when where which who why will with work would write you your`.split(/\s+/));
const WEIGHTS = { title: 12, known: 8, summary: 4, practice: 3, heading: 3, text: 1 };
// Common interview questions whose words aren't in the lesson that covers them.
const KNOWN = {
  'behavioural-interviews': 'disagreed disagreement conflict colleague teammate mistake failure weakness strength proud motivation leadership deadline yourself career hobbies company',
  'complexity-and-hashing': 'two sum, anagram, duplicate, subarray sum, hash map, hash table, big o',
  'two-pointers-and-windows': 'longest substring, sliding window, three sum, container water, palindrome, subarray',
  'dynamic-programming': 'coin change, knapsack, climbing stairs, edit distance, common subsequence, house robber, fibonacci',
  'graphs': 'number islands, grid, bfs, dfs, shortest path, course schedule, word ladder, dijkstra, topological sort',
  'backtracking-and-bits': 'permutations, subsets, n queens, sudoku, bit manipulation',
  'linked-lists-and-trees': 'lru cache, binary tree, bst, cycle, reverse list, lowest ancestor',
  'containers-from-scratch': 'lru cache, implement vector, hash map, trie',
  'stacks-and-monotonic-structures': 'valid parentheses, brackets, min stack, next greater',
  'heaps-and-intervals': 'merge intervals, meeting rooms, top k, median stream, priority queue',
  'mutexes-and-condition-variables': 'mutex, spinlock, producer consumer, semaphore, blocking queue, thread pool',
  'dispatch-costs': 'virtual function, vtable, polymorphism, crtp',
  'counting': 'dice, cards, balls, coins, handshakes',
};
const MOST = 3; // suggestions for each question

// "Caches" and "caching" both become "cach". Pairs of neighbouring words count too, so that "false sharing" is more than its parts.
function terms(text) {
  const words = text.toLowerCase().replace(/[’']\w*/g, '').match(/[a-z][a-z0-9_+]*/g) ?? [];
  const stems = words.map((w) => (COMMON.has(w) ? null : w.length > 4 ? w.replace(/(ing|ed|es|s|e)$/, '') : w.length > 3 ? w.replace(/s$/, '') : w));
  return stems.flatMap((s, i) => (s === null ? [] : stems[i + 1] ? [s, `${s} ${stems[i + 1]}`] : [s]));
}

// The lessons that best match a question, best first. `practice` is a Map of drill and problem slugs to titles.
export function suggestLessons(text, lessons, practice = new Map()) {
  const wanted = [...new Set(terms(text))];
  if (!wanted.length) return [];
  const docs = lessons.map((l) => {
    const count = new Map();
    const add = (part, weight) => { for (const t of terms(part)) count.set(t, (count.get(t) ?? 0) + weight); };
    add(l.title, WEIGHTS.title);
    add(l.summary, WEIGHTS.summary);
    for (const s of [...l.drills, ...l.problems]) add(practice.get(s) ?? '', WEIGHTS.practice);
    for (const line of l.text.split('\n')) add(line, line.startsWith('#') ? WEIGHTS.heading : WEIGHTS.text);
    for (const c of l.checks) add(c.question, WEIGHTS.text);
    for (const phrase of (KNOWN[l.slug] ?? '').split(',')) add(phrase, WEIGHTS.known);
    return { slug: l.slug, count, size: l.text.length };
  });
  const average = docs.reduce((sum, d) => sum + d.size, 0) / docs.length;
  const rarity = new Map(wanted.map((t) => { const n = docs.filter((d) => d.count.has(t)).length; return [t, n ? Math.log(1 + docs.length / n) : 0]; }));
  const scored = docs.map(({ slug, count, size }) => ({ slug, score: wanted.reduce((sum, t) => { const n = count.get(t) ?? 0; return sum + (rarity.get(t) * n) / (n + 2 + (2 * size) / average); }, 0) })).sort((a, b) => b.score - a.score);
  return scored.filter((s) => s.score >= 1.2 && s.score >= scored[0].score * 0.7).slice(0, MOST).map((s) => s.slug);
}

// ---------- The log ----------

export function createRealInterviews({ content, store, fail }) {
  const allLessons = async () => (await content.lessons()).stages.flatMap((s) => s.lessons);

  function text(value, name, limit, required = true) {
    if (typeof value !== 'string') fail(400, `${name} must be text`);
    if (required && !isText(value)) fail(400, `${name} can't be empty`);
    if (value.length > limit) fail(400, `${name} is limited to ${limit} characters`);
    return value.trim();
  }
  function check(body, lessons) {
    const at = typeof body.date === 'string' ? dayFrom(body.date) : null;
    if (at === null || body.date < '2000') fail(400, 'Give the date of the interview, such as 2026-01-31');
    if (at > daysAfter(Date.now(), 0)) fail(400, "The date can't be in the future");
    const entry = { date: body.date, firm: text(body.firm, 'The firm', LIMITS.firm), round: text(body.round, 'The round', LIMITS.round), notes: text(body.notes ?? '', 'Notes', LIMITS.notes, false) };
    if (!Array.isArray(body.questions) || body.questions.length > LIMITS.questions) fail(400, `questions must be a list of up to ${LIMITS.questions}`);
    const known = new Set(lessons.map((l) => l.slug));
    const questions = body.questions.map((q, i) => {
      const name = `Question ${i + 1}`;
      const asked = text(q?.text, name, LIMITS.text);
      if (!RESULTS.includes(q.result)) fail(400, `${name} needs a result: well, partly or badly`);
      if (!Array.isArray(q.lessons) || q.lessons.length > LIMITS.lessons || !q.lessons.every((s) => known.has(s))) fail(400, `${name} has a lesson that isn't on the site, or more than ${LIMITS.lessons} of them`);
      return { text: asked, result: q.result, note: text(q.note ?? '', `The note on question ${i + 1}`, LIMITS.note, false), lessons: [...new Set(q.lessons)] };
    });
    return { ...entry, questions };
  }
  const find = (data, id) => (data.realInterviews ?? []).find((i) => String(i.id) === id) ?? fail(404, 'No such interview');

  return {
    async list() {
      const lessons = (await allLessons()).map(({ slug, title }) => ({ slug, title }));
      const data = store.read(), counts = cameUp(data);
      const topics = lessons.filter((l) => counts.has(l.slug)).map((l) => ({ ...l, ...counts.get(l.slug) }))
        .sort((a, b) => b.times - a.times || b.badly - a.badly || b.partly - a.partly);
      return { interviews: newestFirst(data.realInterviews), topics, lessons };
    },
    async create(body) {
      const entry = check(body, await allLessons());
      return store.update((data) => {
        const list = data.realInterviews ??= [];
        const added = { id: Math.max(Date.now(), ...list.map((i) => i.id + 1)), ...entry }; // never used again after it's deleted
        list.push(added);
        return added;
      });
    },
    // `base` is the entry that this edit started from. If it's different now, another tab has saved since.
    async update(id, { base, ...body }) {
      const entry = check(body, await allLessons());
      return store.update((data) => {
        const old = find(data, id);
        if (!isDeepStrictEqual(old, base)) fail(409, 'This interview was changed in another tab. Copy your text, then reload the page.');
        return Object.assign(old, entry);
      });
    },
    remove(id) {
      return store.update((data) => {
        data.realInterviews?.splice(data.realInterviews.indexOf(find(data, id)), 1);
        return {};
      });
    },
    async suggest({ text: asked }) {
      if (typeof asked !== 'string' || asked.length > LIMITS.text) fail(400, `text must be a string of up to ${LIMITS.text} characters`);
      const [lessons, drills, problems] = await Promise.all([allLessons(), content.drills(), content.problems()]);
      return { lessons: suggestLessons(asked, lessons, new Map([...drills.list, ...problems.list].map((x) => [x.slug, x.title]))) };
    },
  };
}
