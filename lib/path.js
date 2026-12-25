// The interview path in learn/path.json: every lesson once, the likeliest topics first, and never before one it needs.
// `first` lists the drills and problems to do in each stage when time is short.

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
// `left` of the `total` lessons up to that point still need their checks answered correctly.
export function placeInterviews(interviews, lessons, known) {
  return interviews.flatMap(({ type, id, after }) => {
    const at = lessons.findIndex((l) => l.slug === after), info = known.get(`${type}/${id}`);
    if (at < 0 || !info) return [];
    return [{ type, id, after, ...info, total: at + 1, left: lessons.slice(0, at + 1).filter((l) => l.checksRight < l.checkCount).length }];
  });
}
