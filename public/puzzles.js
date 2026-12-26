import { knowList, puzzlePage } from './interview.js';
import { api, formatDate, h, issueList, plural, toast, topicName } from './util.js';

export { puzzlePage };

// The list of puzzles: what to know before each one comes before the button that starts it.
export async function puzzleHome({ navigate }) {
  const { interviews: puzzles, attempts, issues } = await api('GET', '/api/puzzles');

  async function start(slug, timed, claude) {
    try {
      const { id } = await api('POST', '/api/puzzles', { slug, timed, claude });
      navigate(`/puzzles/${id}${claude ? '?claude' : ''}`);
    } catch (e) {
      toast(e.message);
    }
  }

  const card = (p) => {
    const mine = attempts.filter((a) => a.slug === p.slug), active = mine.find((a) => !a.finishedAt), past = mine.filter((a) => a.finishedAt);
    return h('li', { id: p.slug },
      h('h2', {}, p.title),
      h('p', {}, p.summary),
      h('p', { class: 'muted' }, `About ${p.minutes} minutes. ${p.topics.map(topicName).join(', ')}`),
      h('h3', {}, 'What to know first'), knowList(p.know),
      h('div', { class: 'row' }, active
        ? h('a', { class: 'button primary', href: `/puzzles/${active.id}` }, `Continue: ${p.title}`)
        : [h('button', { type: 'button', class: 'primary', onclick: () => start(p.slug, false), 'aria-label': `Start without a clock: ${p.title}` }, 'Start without a clock'),
          h('button', { type: 'button', onclick: () => start(p.slug, true), 'aria-label': `Start against the clock: ${p.title}` }, `${p.minutes} minutes on the clock`),
          h('button', { type: 'button', onclick: () => start(p.slug, true, true), 'aria-label': `Interview with Claude: ${p.title}` }, 'Interview with Claude')]),
      past.length > 0 && h('details', {}, h('summary', {}, plural(past.length, 'past attempt')),
        h('ul', { class: 'submissions' }, past.map((a) => h('li', {},
          h('a', { href: `/puzzles/${a.id}` }, `${a.solved} of ${plural(a.reached, 'part')} solved`), a.passed !== null && h('span', { class: a.passed ? 'good' : 'bad' }, a.passed ? 'Pass' : 'Fail'), h('span', { class: 'muted when' }, formatDate(a.startedAt)))))));
  };
  const el = h('div', { class: 'page lesson' },
    h('h1', {}, 'Puzzles'),
    h('p', {}, 'Problems that need an idea of your own more than a pattern you know. Each starts vague, as it might in an interview at a trading firm, and it\'s your job to ask what\'s missing. Once you solve a part, the interviewer adds a restriction that breaks your answer, and you rework it.'),
    h('p', {}, 'The interviewer\'s changes stay hidden until you reach them. The problems are original, in the style that candidates and firms describe.'),
    h('p', {}, h('strong', {}, 'Interview with Claude'), ' makes it a spoken interview, against the clock, with 10 minutes more than usual. You copy a prompt into Claude, turn on voice mode and write your code here. At the end, you paste Claude\'s results back, and the site decides whether you passed.'),
    h('ul', { class: 'puzzles' }, puzzles.map(card)), issueList(issues));
  const target = location.hash && [...el.querySelectorAll('.puzzles > li')].find((li) => `#${li.id}` === location.hash);
  if (target) setTimeout(() => target.scrollIntoView(), 50);
  return { title: 'Puzzles', el };
}
