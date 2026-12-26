import { knowList, puzzlePage } from './interview.js';
import { readiness, startInterview } from './roadmap.js';
import { api, formatDate, h, issueList, plural, topicName } from './util.js';

export { puzzlePage };

// The list of puzzles: what to know before each one comes before the button that starts it.
export async function puzzleHome({ navigate }) {
  const [{ interviews: puzzles, attempts, issues }, { interviews: placed }] = await Promise.all([api('GET', '/api/puzzles'), api('GET', '/api/learn')]);
  const at = (p) => placed.find((i) => i.type === 'puzzle' && i.id === p.slug);

  const start = (p, timed, claude) => startInterview({ type: 'puzzle', id: p.slug, title: p.title }, at(p), navigate, { timed, claude });

  const card = (p) => {
    const mine = attempts.filter((a) => a.slug === p.slug), active = mine.find((a) => !a.finishedAt), past = mine.filter((a) => a.finishedAt);
    return h('li', { id: p.slug },
      h('h2', {}, p.title),
      h('p', {}, p.summary),
      h('p', { class: 'muted' }, `About ${p.minutes} minutes. ${p.topics.map(topicName).join(', ')}${at(p) ? `. ${readiness(at(p))}` : ''}`),
      h('h3', {}, 'What to know first'), knowList(p.know),
      h('div', { class: 'row' }, active
        ? h('a', { class: 'button primary', href: `/puzzles/${active.id}` }, `Continue: ${p.title}`)
        : [h('button', { type: 'button', class: 'primary', onclick: () => start(p, false), 'aria-label': `Start without a clock: ${p.title}` }, 'Start without a clock'),
          h('button', { type: 'button', onclick: () => start(p, true), 'aria-label': `Start against the clock: ${p.title}` }, `${p.minutes} minutes on the clock`),
          h('button', { type: 'button', onclick: () => start(p, true, true), 'aria-label': `Interview with Claude: ${p.title}` }, 'Interview with Claude')]),
      past.length > 0 && h('details', {}, h('summary', {}, plural(past.length, 'past attempt')),
        h('ul', { class: 'submissions' }, past.map((a) => h('li', {},
          h('a', { href: `/puzzles/${a.id}` }, `${a.solved} of ${plural(a.reached, 'part')} solved`), a.passed !== null && h('span', { class: a.passed ? 'good' : 'bad' }, a.passed ? 'Pass' : 'Fail'), h('span', { class: 'muted when' }, formatDate(a.startedAt)))))));
  };
  const el = h('div', { class: 'page lesson' },
    h('h1', {}, 'Puzzles'),
    h('p', {}, 'Problems that need an idea of your own more than a pattern you know. Each starts vague, as it might in an interview at a trading firm, and it\'s your job to ask what\'s missing. Once you solve a part, the interviewer adds a restriction that breaks your answer, and you rework it.'),
    h('p', {}, 'The interviewer\'s changes stay hidden until you reach them. The problems are original, in the style that candidates and firms describe. The ', h('a', { href: '/roadmap' }, 'roadmap'), ' shows when to try each one.'),
    h('p', {}, h('strong', {}, 'Interview with Claude'), ' makes it a spoken interview, against the clock, with 10 minutes more than usual. You copy a prompt into Claude, turn on voice mode and write your code here. At the end, you paste Claude\'s results back, and the site decides whether you passed.'),
    h('ul', { class: 'puzzles' }, puzzles.map(card)), issueList(issues));
  const target = location.hash && [...el.querySelectorAll('.puzzles > li')].find((li) => `#${li.id}` === location.hash);
  if (target) setTimeout(() => target.scrollIntoView(), 50);
  return { title: 'Puzzles', el };
}
