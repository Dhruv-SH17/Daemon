import { lessonProgress } from './progress.js';

// The interview path in learn/path.json: every lesson once, the likeliest topics first, and never before one it needs.
// `first` lists the drills and problems to do in each stage when time is short.
// `larger` has the lessons that each debugging exercise and project stage needs.
// `priority` groups the lessons to learn before an interview that's soon, the likeliest first. lib/study-plan.js uses it.

// Returns what's wrong with the path, or an empty list.
export function pathIssues(path, lessons) {
  const issues = [], place = new Map();
  const known = new Map(lessons.map((l) => [l.slug, l]));
  for (const slug of path.stages.flatMap((s) => s.lessons)) {
    if (!known.has(slug)) issues.push(`no lesson called ${slug}`);
    if (place.has(slug)) issues.push(`${slug} is listed twice`);
    place.set(slug, place.size);
  }
  for (const slug of known.keys()) if (!place.has(slug)) issues.push(`${slug} is missing`);
  for (const [slug, needs] of Object.entries(path.needs)) {
    if (!place.has(slug)) issues.push(`needs: no lesson called ${slug}`);
    for (const n of needs) if (!(place.get(n) < place.get(slug))) issues.push(`${slug} comes before ${n}, which it needs`);
  }
  const reached = new Set();
  for (const s of path.stages) {
    s.lessons.forEach((l) => reached.add(l));
    for (const kind of ['drills', 'problems']) {
      const here = new Set([...reached].flatMap((l) => known.get(l)?.[kind] ?? []));
      for (const slug of s.first[kind]) if (!here.has(slug)) issues.push(`${s.title}: no lesson up to here has ${slug}`);
    }
  }
  const placed = new Set(path.interviews?.map((i) => `${i.type}/${i.id}`)), ranked = new Set();
  for (const p of path.priority ?? []) {
    for (const l of p.lessons) {
      if (!place.has(l)) issues.push(`priority: no lesson called ${l}`);
      if (ranked.has(l)) issues.push(`priority: ${l} is listed twice`);
      ranked.add(l);
    }
    for (const s of p.problems) if (!path.stages.some((x) => x.first.problems.includes(s))) issues.push(`priority: ${s} isn't one of the problems to do first`);
    for (const d of p.debugging ?? []) if (!path.larger?.some((x) => x.kind === 'debugging' && x.slug === d)) issues.push(`priority: ${d} isn't in larger`);
    for (const i of p.interviews) if (!placed.has(i)) issues.push(`priority: no interview called ${i}`);
  }
  for (const x of path.larger ?? []) for (const n of x.needs) if (!place.has(n)) issues.push(`larger: ${x.slug} needs ${n}, which isn't a lesson`);
  return issues;
}

// The stages with their lessons filled in. Any lesson that the path leaves out goes at the end, so none is hidden.
export function pathStages(path, lessons) {
  const left = new Map(lessons.map((l) => [l.slug, l]));
  const stages = path.stages.map((s) => ({
    ...s, lessons: s.lessons.map((slug) => { const l = left.get(slug); left.delete(slug); return l; }).filter(Boolean),
  }));
  if (left.size) stages.push({ id: 'other', title: 'Not placed yet', summary: '', lessons: [...left.values()], first: { drills: [], problems: [] } });
  return stages.filter((s) => s.lessons.length);
}

// The interviews, in order, each placed after the lesson called `after`. `known` maps "type/id" to its { title, summary, done }.
// `left` of the `total` lessons up to that point still need their checks answered correctly. A puzzle has `uses`, the lessons that
// teach what to know first, and only those count. Any that come later on the path are left out: its own page explains enough.
export function placeInterviews(interviews, lessons, known) {
  return interviews.flatMap(({ type, id, after }) => {
    const at = lessons.findIndex((l) => l.slug === after), info = known.get(`${type}/${id}`);
    if (at < 0 || !info) return [];
    const { uses, ...shown } = info, before = lessons.slice(0, at + 1).filter((l) => !uses || uses.includes(l.slug));
    return [{ type, id, after, ...shown, ...(uses && { needs: before.map((l) => l.slug) }), total: before.length, left: before.filter((l) => l.checksRight < l.checkCount).length }];
  });
}

// The same for the user's own progress. Takes what content.lessons() returns, and the site's mocks, interviews and puzzles.
export async function interviewPlaces({ stages, interviews: placed }, { mocks, interviews, puzzles, store }) {
  const [{ kinds, mocks: taken }, changing, puzzled] = await Promise.all([mocks.list(), interviews.list(), puzzles.list()]);
  const data = store.read(); // after the lists, since they mark interviews that ran out of time
  const known = new Map([
    ...kinds.map((k) => [`mock/${k.id}`, { title: k.title, summary: k.summary, done: taken.some((m) => m.kind === k.id && m.finishedAt) }]),
    ...changing.interviews.map((i) => [`changing/${i.slug}`, { title: i.title, summary: i.summary, minutes: i.minutes, done: changing.attempts.some((a) => a.slug === i.slug && a.finishedAt) }]),
    ...puzzled.interviews.map((i) => [`puzzle/${i.slug}`, { title: i.title, summary: i.summary, minutes: i.minutes, uses: i.know.flatMap((k) => k.lessons), done: puzzled.attempts.some((a) => a.slug === i.slug && a.finishedAt) }]),
    ['stories/stories', { title: 'Behavioural questions', summary: 'Write down your stories, and practise telling them against the clock.', done: data.stories?.practice?.length > 0 }],
  ]);
  return placeInterviews(placed, stages.flatMap((s) => s.lessons).map((l) => ({ slug: l.slug, ...lessonProgress(l, data) })), known);
}
