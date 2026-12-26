import { check } from './learn.js';
import { addForm, inDays, timerDialog } from './review-later.js';
import { api, capital, h, plural, toast, topicName } from './util.js';

const KIND_NAMES = { problems: 'Problem', drills: 'Drill', debugging: 'Debugging', project: 'Project' };

// Multiple choice questions and lesson checks are answered at different addresses. Both return { last, result, review }.
async function send(item, answer) {
  if (item.type === 'check') return api('POST', `/api/checks/${item.id}/answer`, { answer });
  const { correct, choice, review, ...result } = await api('POST', `/api/mcq/${item.id}/answer`, { choice: answer });
  return { last: { correct, answer: choice }, result, review };
}

function forecast(days) {
  const most = Math.max(...days.map((d) => d.count), 1);
  return h('ol', { class: 'forecast' }, days.map((d) => {
    const bar = h('span', { class: 'forecast-bar', 'aria-hidden': 'true' });
    bar.style.height = `${(100 * d.count) / most}%`;
    return h('li', {}, h('span', { class: 'num' }, d.count), h('span', { class: 'forecast-space' }, bar),
      h('span', { class: 'muted' }, new Date(d.day).toLocaleDateString('en-GB', { weekday: 'short' })));
  }));
}

export async function reviewPage({ signal }) {
  const el = h('div', { class: 'page practice' });
  let plan;

  async function reload() {
    try {
      plan = await api('GET', '/api/review');
      if (!signal.aborted) home();
    } catch (e) {
      toast(e.message);
    }
  }

  function customRow(item, due) {
    const change = async () => {
      if (await timerDialog({ title: item.title, timer: item, item }) !== undefined) await reload();
    };
    const solved = async () => {
      try {
        await api('DELETE', `/api/review/custom/${item.id}`, {});
        toast('Well done. It won\'t come back unless you add it again.');
        await reload();
      } catch (e) {
        toast(e.message);
      }
    };
    // Nothing links to a problem that's still waiting, so that it isn't seen early.
    const href = due && (item.kind ? `/${item.kind}/${item.slug}?review=1` : item.url);
    return h('li', {},
      h('div', { class: 'what' }, href ? h('a', { href, ...(!item.kind && { target: '_blank', rel: 'noopener noreferrer' }) }, item.title) : h('strong', {}, item.title),
        h('p', {}, `${KIND_NAMES[item.kind] ?? 'From elsewhere'}. ${due ? `Set for ${plural(item.days, 'day')}` : `Comes back ${inDays(item.due)}`}`)),
      h('div', { class: 'row' },
        due && !item.kind && h('button', { type: 'button', 'aria-label': `Solved ${item.title}`, onclick: solved }, 'Solved it'),
        h('button', { type: 'button', class: 'quiet', 'aria-label': `Change the timer for ${item.title}`, onclick: change }, 'Change')));
  }

  const custom = () => h('section', {}, h('h2', {}, 'Your coding problems'),
    h('p', {}, 'Pick a problem and how many days to wait. It stays hidden until then, so you find out whether you really learnt it.'),
    plan.custom.length > 0 && [h('p', { class: 'tally' }, h('strong', {}, plan.customDue), ' due today'),
      h('ol', { class: 'problem-list custom' }, plan.custom.map((item) => customRow(item, true)))],
    addForm((added) => { toast(`${added.title} comes back ${inDays(added.due)}.`); reload(); }),
    plan.waiting.length > 0 && h('details', {}, h('summary', {}, `${plan.waiting.length} waiting`),
      h('ol', { class: 'problem-list custom' }, plan.waiting.map((item) => customRow(item, false)))));

  function home() {
    const quick = plan.quick.length;
    el.replaceChildren(...[
      h('h1', {}, 'Review'),
      h('p', {}, 'What you\'ve learnt comes back after a few days, then after weeks and months. Anything you get wrong comes back the next day, and is asked first.'),
      !plan.tracked && h('p', { class: 'muted' }, 'Nothing to review yet. Answer some checks or questions, or solve a drill, and they\'ll appear here when they\'re due.'),
      plan.tracked > 0 && h('section', {}, h('h2', {}, 'Questions'),
        h('p', { class: 'tally' }, h('strong', {}, plan.quickDue), ` due today${plan.missedDue ? `, ${plan.missedDue} of them wrong last time` : ''}`),
        quick > 0 && h('p', {}, h('button', { type: 'button', class: 'primary', onclick: session }, quick < plan.quickDue ? `Review the first ${quick}` : `Review ${plural(quick, 'question')}`))),
      plan.tracked > 0 && h('section', {}, h('h2', {}, 'Drills'),
        plan.drills.length
          ? [h('p', {}, `${plural(plan.drillsDue, 'drill')} to solve again from the starter code. Your earlier code is kept.`),
            h('ol', { class: 'problem-list items' }, plan.drills.map((d) => h('li', {}, h('span', { class: 'state state-attempted' }, 'Due'),
              h('div', { class: 'what' }, h('a', { href: `/drills/${d.slug}?review=1` }, d.title), h('p', {}, d.summary)),
              h('span', {}, capital(d.difficulty)), h('span', { class: 'minutes' }, d.estimatedMinutes ? `${d.estimatedMinutes} min` : ''))))]
          : h('p', { class: 'muted' }, 'No drills are due.')),
      custom(),
      plan.tracked > 0 && h('section', {}, h('h2', {}, 'Next 7 days'), forecast(plan.forecast)),
    ].filter(Boolean));
  }

  function session() {
    const items = plan.quick;
    const results = [];
    let answered = false;
    const next = h('button', { type: 'button', onclick: advance });
    const note = h('span', { class: 'muted' });
    let at = -1;

    function advance() {
      at++;
      if (at >= items.length) return finish();
      answered = false;
      const item = items[at];
      note.textContent = item.options ? `Press 1 to ${item.options.length} to answer` : '';
      next.textContent = 'Skip';
      next.className = '';
      const question = check(item, at + 1, {
        retry: false, numbered: true,
        send: (answer) => send(item, answer),
        done: ({ last, review }) => {
          answered = true;
          results.push(last.correct);
          note.textContent = `Comes back ${inDays(review.due)}`;
          next.textContent = at === items.length - 1 ? 'Finish' : 'Next';
          next.className = 'primary';
          next.focus({ preventScroll: true });
        },
      });
      el.replaceChildren(
        h('p', { class: 'facts' }, h('span', {}, `${at + 1} of ${items.length}`),
          item.lesson ? h('a', { href: `/learn/${item.lesson.slug}` }, item.lesson.title) : h('span', {}, topicName(item.topic)),
          item.missed && h('span', { class: 'bad' }, 'Wrong last time')),
        h('h1', { class: 'visually-hidden' }, `Review question ${at + 1}`),
        h('ol', { class: 'checks' }, question),
        h('div', { class: 'practice-bar' }, note, next));
      scrollTo(0, 0);
      (question.querySelector('input') ?? document.getElementById('main')).focus({ preventScroll: true });
    }

    async function finish() {
      const right = results.filter(Boolean).length;
      try { plan = await api('GET', '/api/review'); } catch { /* the old plan is only used for the count below */ }
      if (signal.aborted) return;
      const back = h('button', { type: 'button', onclick: () => { home(); scrollTo(0, 0); } }, 'Back to review');
      el.replaceChildren(...[h('h1', {}, results.length ? `${right} of ${results.length} right` : 'No questions answered'),
        right < results.length && h('p', {}, `${plural(results.length - right, 'question')} to try again tomorrow.`),
        plan.quickDue > 0 && h('p', {}, `${plural(plan.quickDue, 'question')} still due today.`),
        h('p', {}, back)].filter(Boolean));
      scrollTo(0, 0);
      back.focus();
    }

    controls = { pick: (n) => { if (!answered) el.querySelectorAll('button.option')[n - 1]?.click(); } };
    advance();
  }

  let controls = null;
  document.addEventListener('keydown', (e) => {
    if (e.ctrlKey || e.metaKey || e.altKey || e.repeat || !controls || e.target.closest('input')) return;
    if (/^[1-4]$/.test(e.key)) { e.preventDefault(); controls.pick(Number(e.key)); }
  }, { signal });

  plan = await api('GET', '/api/review');
  home();
  return { title: 'Review', el };
}
