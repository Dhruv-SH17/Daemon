import { planSection } from './plan.js';
import { RECENT, topicStats, WEAK_BELOW } from './topics.js';
import { api, bar, byName, capital, confirmDialog, DIFFICULTIES, h, issueList, plural, toast, topicName } from './util.js';

const progressRow = (label, done, total, href) => h('li', {},
  h('a', { href }, label), bar(done, total), h('span', { class: 'num' }, `${done} of ${total}`));

// With a plan for the interview, that says what's next, so only things already begun are listed here.
function nextUp(problems, questions, lessons, review, stages, interview, planned) {
  const lesson = !planned && lessons.find((l) => l.status !== 'done');
  const active = problems.filter((p) => p.status === 'attempted').sort((a, b) => b.lastAt - a.lastAt)[0];
  const problem = active ?? (!planned && problems.find((p) => p.status === 'new'));
  const unanswered = questions.filter((q) => !q.attempts.length).length;
  const started = unanswered < questions.length;
  const stage = stages.some((s) => s.status !== 'new') && stages.find((s) => s.status !== 'solved'); // only once it's begun
  const due = planned ? 0 : review.quickDue + review.drillsDue + review.customDue;
  if (planned) interview = null;
  if (planned && !problem && !unanswered && !stage) return null;
  if (!interview && !lesson && !problem && !unanswered && !due && !stage) {
    return h('p', {}, problems.length || questions.length
      ? "You've finished everything. Practise the weak topics below, or go back over your wrong answers."
      : 'There are no problems or questions yet.');
  }
  return h('section', { class: 'next-up', 'aria-label': 'Continue' },
    due > 0 && h('div', {},
      h('p', { class: 'label' }, 'Review first'),
      h('a', { class: 'big-link', href: '/review' }, `${due} due today`),
      h('p', { class: 'muted' }, new Intl.ListFormat('en-GB').format([review.quickDue && plural(review.quickDue, 'question'), review.drillsDue && plural(review.drillsDue, 'drill'), review.customDue && plural(review.customDue, 'coding problem')].filter(Boolean)))),
    lesson && h('div', {},
      h('p', { class: 'label' }, lesson.status === 'started' ? 'Continue' : 'Next lesson'),
      h('a', { class: 'big-link', href: `/learn/${lesson.slug}` }, lesson.title),
      h('p', { class: 'muted' }, lesson.summary)),
    interview && h('div', {},
      h('p', { class: 'label' }, 'Ready for an interview'),
      h('a', { class: 'big-link', href: interview.type === 'stories' ? '/mock/stories' : '/mock' }, interview.title),
      h('p', { class: 'muted' }, interview.summary)),
    problem && h('div', {},
      h('p', { class: 'label' }, active ? 'Continue' : 'Next problem'),
      h('a', { class: 'big-link', href: `/problems/${problem.slug}` }, problem.title),
      h('p', { class: 'muted' }, problem.summary)),
    stage && h('div', {},
      h('p', { class: 'label' }, 'Project'),
      h('a', { class: 'big-link', href: `/project/${stage.slug}` }, stage.title),
      h('p', { class: 'muted' }, stage.summary)),
    unanswered > 0 && h('div', {},
      h('p', { class: 'label' }, started ? 'Continue' : 'Start'),
      h('a', { class: 'big-link', href: '/questions/practise?only=unanswered' }, 'Multiple choice'),
      h('p', { class: 'muted' }, `${plural(unanswered, 'question')} not answered yet`)));
}

export async function dashboard({ navigate }) {
  const [{ problems, issues: pi }, { questions, issues: qi }, { stages: path, interviews, issues: li }, review, { stages, issues: si }, { exercises, issues: di }, { plan }] = await Promise.all([api('GET', '/api/problems'), api('GET', '/api/mcq'), api('GET', '/api/learn'), api('GET', '/api/review'), api('GET', '/api/project'), api('GET', '/api/debugging'), api('GET', '/api/plan')]);
  const lessons = path.flatMap((s) => s.lessons); // in the order to study them
  const solved = problems.filter((p) => p.status === 'solved');
  const answered = questions.filter((q) => q.attempts.length);
  const wrong = answered.filter((q) => !q.attempts.at(-1).correct);
  const stats = topicStats(questions);
  const weak = [...stats].filter(([, t]) => t.weak).sort((a, b) => a[1].accuracy - b[1].accuracy);
  const topics = [...new Set([...problems.flatMap((p) => p.topics), ...stats.keys()])].sort(byName);

  async function reset() {
    const ok = await confirmDialog({
      title: 'Reset all progress?',
      text: 'This clears your code, submissions and answers, and starts again from nothing. Your notes, behavioural stories, real interviews, interview date and review timers are kept. A backup of the progress file is kept in the data folder.',
      action: 'Reset progress', danger: true,
    });
    if (!ok) return;
    try {
      const { backup } = await api('POST', '/api/progress/reset', { confirm: 'reset' });
      for (const k of Object.keys(localStorage)) if (/^(draft|hints|timer|mock|review):/.test(k)) localStorage.removeItem(k);
      toast(backup ? `Progress reset. Backup: ${backup}` : 'Progress reset.');
      navigate('/');
    } catch (e) {
      toast(e.message);
    }
  }

  const el = h('div', { class: 'page' },
    h('h1', { class: 'visually-hidden' }, 'Dashboard'),
    planSection(plan),
    nextUp(problems, questions, lessons, review, stages, interviews.find((i) => !i.left && !i.done), plan?.days >= 0),
    lessons.length > 0 && h('section', {},
      h('h2', {}, 'Roadmap'),
      h('ul', { class: 'progress-list' }, path.map((t) => progressRow(t.title, t.lessons.filter((l) => l.status === 'done').length, t.lessons.length, `/roadmap#stage-${t.id}`)))),
    stages.length + exercises.length > 0 && h('section', {},
      h('h2', {}, 'Larger code'),
      h('ul', { class: 'progress-list' },
        exercises.length > 0 && progressRow('Debugging', exercises.filter((x) => x.status === 'solved').length, exercises.length, '/debugging'),
        stages.length > 0 && progressRow('Trading system', stages.filter((s) => s.status === 'solved').length, stages.length, '/project'))),
    h('div', { class: 'columns' },
      h('section', {},
        h('h2', {}, 'Problems'),
        h('p', { class: 'tally' }, h('strong', {}, solved.length), ` of ${problems.length} solved`),
        h('ul', { class: 'progress-list' }, DIFFICULTIES.map((d) => {
          const all = problems.filter((p) => p.difficulty === d);
          return progressRow(capital(d), all.filter((p) => p.status === 'solved').length, all.length, `/problems?difficulty=${d}`);
        }))),
      h('section', {},
        h('h2', {}, 'Questions'),
        h('p', { class: 'tally' }, h('strong', {}, answered.length), ` of ${questions.length} answered`,
          wrong.length > 0 && [', ', h('a', { href: '/wrong' }, `${wrong.length} to go over again`)]),
        h('ul', { class: 'progress-list' }, DIFFICULTIES.map((d) => {
          const all = questions.filter((q) => q.difficulty === d);
          return progressRow(capital(d), all.filter((q) => q.attempts.length).length, all.length, `/questions?difficulty=${d}`);
        })))),
    h('section', {},
      h('h2', {}, 'Weak topics'),
      weak.length
        ? h('ul', { class: 'weak' }, weak.map(([t, s]) => h('li', {},
          h('a', { href: `/questions/practise?topic=${t}&only=all` }, topicName(t)),
          h('span', { class: 'muted' }, ` ${Math.round(s.accuracy * 100)}% right recently`))))
        : h('p', { class: 'muted' }, answered.length
          ? `None at the moment. A topic is listed here when fewer than ${WEAK_BELOW * 100}% of your last ${RECENT} answers in it were right.`
          : 'Answer some questions to find out which topics need work.')),
    topics.length > 0 && h('section', {},
      h('h2', {}, 'By topic'),
      h('div', { class: 'table-wrap' }, h('table', { class: 'topics' },
        h('thead', {}, h('tr', {}, ['Topic', 'Problems solved', 'Questions answered', 'Recent accuracy'].map((t) => h('th', { scope: 'col' }, t)))),
        h('tbody', {}, topics.map((t) => {
          const ps = problems.filter((p) => p.topics.includes(t));
          const s = stats.get(t);
          return h('tr', {},
            h('th', { scope: 'row' }, topicName(t)),
            h('td', {}, ps.length ? h('a', { href: `/problems?topic=${t}` }, `${ps.filter((p) => p.status === 'solved').length} of ${ps.length}`) : '–'),
            h('td', {}, s ? h('a', { href: `/questions?topic=${t}` }, `${s.answered} of ${s.total}`) : '–'),
            h('td', {}, typeof s?.accuracy === 'number' ? `${Math.round(s.accuracy * 100)}%` : '–'));
        }))))),
    h('footer', { class: 'page-end' },
      h('button', { type: 'button', class: 'quiet', onclick: reset }, 'Reset progress'),
      issueList([...li, ...pi, ...si, ...di, ...qi])));
  return { title: 'Dashboard', el };
}
