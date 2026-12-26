// Finds lessons, exercises, interviews, pages, the user's notes and their real interviews by their words.
const MOST = 30;
const PAGES = [
  ['Dashboard', '/'], ['Roadmap', '/roadmap'], ['Problems', '/problems'], ['Puzzles', '/puzzles'], ['Debugging', '/debugging'], ['Project', '/project'], ['Questions', '/questions'],
  ['Review', '/review'], ['Mock interviews', '/mock'], ['Behavioural stories', '/mock/stories'], ['Real interviews', '/interviews'], ['Wrong answers', '/wrong'],
];
// Hyphens and Markdown marks become spaces, so "false sharing" finds "false-sharing". Words keep symbols such as those in "c++" and "std::move".
const plain = (text) => text.toLowerCase().replace(/[`*_|]/g, '').replace(/[-–/\s]+/g, ' ');

// 3 for a word at the start of one in `text`, 1 for one inside, 0 if it isn't there.
function match(word, text) {
  const at = text.indexOf(word);
  if (at < 0) return 0;
  return at === 0 || text.includes(` ${word}`) || text.includes(`(${word}`) ? 3 : 1;
}

// The line of a lesson or note that has the most of the words, with the heading above it.
function bestLine(words, text) {
  let heading = '', best = { count: 0 }, fenced = false;
  for (const line of text.split('\n')) {
    if (/^\s*(```|~~~)/.test(line)) { fenced = !fenced; continue; }
    if (!fenced && line.startsWith('#')) heading = line.replace(/^#+\s*/, '').replaceAll('`', '');
    const p = plain(line), count = words.filter((w) => p.includes(w)).length;
    if (count > best.count) best = { count, heading, line: line.replace(/^[#>\-\s]+/, '').replace(/[`*]/g, '').replace(/\[([^\]]+)\]\([^)]*\)/g, '$1').trim() };
  }
  if (!best.count) return null;
  const { line } = best, at = Math.max(0, line.toLowerCase().indexOf(words.find((w) => plain(line).includes(w))) - 50);
  return { ...best, line: `${at ? '…' : ''}${line.slice(at, at + 140)}${line.length > at + 140 ? '…' : ''}` };
}

const longDate = (date) => new Date(`${date}T12:00`).toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric' });
const BONUS = { 'Real interview': 5, Lesson: 4, 'Your notes': 3, Problem: 2 }; // when the match is as good

// Each list has { title, summary, topics?, text? } and the page it's on. Every word has to be somewhere in a result.
export function search(q, { lessons = [], drills = [], problems = [], exercises = [], stages = [], interviews = [], puzzles = [], notes = {}, realInterviews = [] }) {
  const words = [...new Set(plain(String(q)).trim().split(' ').filter(Boolean))].slice(0, 8);
  if (!words.length) return [];
  const at = (kind, type, list) => list.map((x) => ({ type, title: x.title, href: `/${kind}/${x.slug}`, summary: x.summary, extra: (x.topics ?? []).join(' '), text: x.text }));
  const title = new Map(lessons.map((l) => [l.slug, l.title]));
  const all = [
    ...PAGES.map(([name, href]) => ({ type: 'Page', title: name, href, summary: '' })),
    ...at('learn', 'Lesson', lessons), ...at('drills', 'Drill', drills), ...at('problems', 'Problem', problems), ...at('debugging', 'Debugging', exercises), ...at('project', 'Project', stages),
    ...interviews.filter((i) => i.type !== 'puzzle').map((i) => ({ type: 'Interview', title: i.title, href: i.type === 'stories' ? '/mock/stories' : '/mock', summary: i.summary ?? '' })),
    ...puzzles.map((p) => ({ type: 'Puzzle', title: p.title, href: `/puzzles#${p.slug}`, summary: p.summary, extra: p.topics.join(' ') })),
    ...Object.entries(notes).filter(([slug]) => title.has(slug)).map(([slug, n]) => ({ type: 'Your notes', title: title.get(slug), href: `/learn/${slug}`, summary: '', text: n.text, quiet: true })),
    ...realInterviews.map((i) => ({ type: 'Real interview', title: `${i.firm}: ${i.round}`, href: `/interviews#interview-${i.id}`, summary: longDate(i.date), text: [...i.questions.flatMap((q) => [q.text, q.note]), i.notes].join('\n') })),
  ];
  const found = all.flatMap((x, order) => {
    const [name, about, text] = [x.quiet ? '' : plain(x.title), plain(`${x.summary} ${x.extra ?? ''}`), x.text ? plain(x.text) : ''];
    const scores = words.map((w) => match(w, name) * 10 || match(w, about) * 2 || Math.min(1, match(w, text)));
    if (scores.includes(0)) return [];
    const phrase = words.join(' '), line = x.text && scores.some((s) => s <= 1) ? bestLine(words, x.text) : null;
    const score = scores.reduce((a, b) => a + b, 0) / words.length + (name === phrase ? 30 : name.startsWith(phrase) ? 10 : name.includes(phrase) ? 8 : 0)
      + (text.includes(phrase) ? 1 : 0) + (BONUS[x.type] ?? 0) + (line && plain(line.heading).includes(phrase) ? 3 : 0);
    return [{ score, order, type: x.type, title: x.title, href: x.href, detail: line && line.line !== line.heading ? line.line : x.summary, ...(line?.heading && { heading: line.heading }) }];
  });
  return found.sort((a, b) => b.score - a.score || a.order - b.order).slice(0, MOST).map(({ score, order, ...x }) => x);
}
