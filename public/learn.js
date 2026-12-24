import { api, capital, h, issueList, markdown, plural, shuffled, toast } from './util.js';

const minutes = (n) => (n ? `${n} min` : '');

export async function learnHome() {
  const { tracks, issues } = await api('GET', '/api/learn');
  const all = tracks.flatMap((t) => t.lessons);
  const next = all.find((l) => l.status !== 'done');
  const el = h('div', { class: 'page' },
    h('h1', {}, 'Learn'),
    all.length
      ? h('p', {}, 'Each lesson has a short explanation, a few checks and coding drills. A lesson is done when the checks are right and the drills are solved. ',
        `${all.filter((l) => l.status === 'done').length} of ${plural(all.length, 'lesson')} done.`)
      : h('p', { class: 'muted' }, 'There are no lessons yet.'),
    next && h('p', {}, h('a', { class: 'button primary', href: `/learn/${next.slug}` }, `${next.status === 'started' ? 'Continue' : 'Start'}: ${next.title}`)),
    tracks.map((t) => h('section', { class: 'track', id: t.id },
      h('h2', {}, t.title), h('p', {}, t.summary),
      h('ol', { class: 'problem-list lessons' }, t.lessons.map((l) => h('li', {},
        h('span', { class: `state state-${l.status}` }, capital(l.status)),
        h('div', { class: 'what' }, h('a', { href: `/learn/${l.slug}` }, l.title), h('p', {}, l.summary)),
        h('span', {}, l.drillCount ? `${l.drillsSolved} of ${plural(l.drillCount, 'drill')}` : ''),
        h('span', { class: 'minutes' }, minutes(l.minutes))))))),
    issueList(issues));
  // The router scrolls to the top first, so go to a linked track afterwards.
  if (location.hash) setTimeout(() => document.getElementById(location.hash.slice(1))?.scrollIntoView());
  return { title: 'Learn', el };
}

// One question. It keeps its last answer, and can be tried again unless `retry` is false.
// Reviews pass their own `send`, and are told through `done` when it's been answered.
export function check(c, number, { retry: canRetry = true, send: post = (answer) => api('POST', `/api/checks/${c.id}/answer`, { answer }), done, numbered = false } = {}) {
  const el = h('li', { class: 'check' });
  let { last, result = null } = c;
  const order = c.options && shuffled(c.options.keys(), `${c.id}:${Date.now()}`);
  let revealed = false, busy = false;

  async function send(answer) {
    if (busy) return;
    busy = true;
    try {
      const reply = await post(answer);
      ({ last, result } = reply);
      revealed = false;
      draw();
      if (done) done(reply); else el.querySelector('.verdict-line').focus();
    } catch (e) {
      toast(e.message);
    } finally {
      busy = false;
    }
  }
  function retry() {
    last = result = null;
    draw();
    el.querySelector('input, .option').focus();
  }

  function options() {
    return h('ol', { class: 'options' }, order.map((i, place) => {
      const text = c.options[i];
      const key = h('span', { class: 'key', 'aria-hidden': 'true' }, numbered ? place + 1 : String.fromCharCode(65 + place));
      if (!last) return h('li', {}, h('button', { type: 'button', class: 'option', onclick: () => send(i) }, key, markdown(text)));
      const right = i === result.correctIndex, chosen = i === last.answer;
      return h('li', {}, h('div', { class: `option done ${right ? 'right' : chosen ? 'wrong' : ''}` }, key,
        h('div', {}, (right || chosen) && h('p', { class: 'tag' }, right ? (chosen ? 'Your answer, correct' : 'Correct answer') : 'Your answer, wrong'),
          markdown(text), result.whys[i] && markdown(result.whys[i], 'prose why'))));
    }));
  }
  function numeric() {
    const input = h('input', { type: 'text', autocomplete: 'off', required: true, value: last ? String(Number(last.answer.toPrecision(8))) : '', readonly: Boolean(last) });
    return h('form', { onsubmit: (e) => { e.preventDefault(); if (!last) send(input.value); } },
      h('label', { class: 'field' }, h('span', {}, `Your answer${c.unit ? ` (${c.unit})` : ''}`), input),
      !last && h('button', { type: 'submit' }, 'Check'));
  }

  function draw() {
    const hidden = canRetry && last && !last.correct && !c.options && !revealed; // let the user try a number again first
    el.replaceChildren(...[
      markdown(`**${number}.** ${c.question}`),
      c.options ? options() : numeric(),
      last && h('p', { class: `verdict-line ${last.correct ? 'good' : 'bad'}`, role: 'status', tabindex: -1 }, last.correct ? 'Correct' : 'Not right'),
      last && !hidden && markdown(c.options || last.correct ? result.explanation : `The answer is **${Number(result.answer.toPrecision(6))}**.\n\n${result.explanation}`),
      last && canRetry && h('div', { class: 'row' },
        h('button', { type: 'button', onclick: retry }, 'Try again'),
        hidden && h('button', { type: 'button', onclick: () => { revealed = true; draw(); } }, 'Show the answer')),
    ].filter(Boolean));
  }
  draw();
  return el;
}

export const itemList = (kind, items) => h('ol', { class: 'problem-list items' }, items.map((p) => h('li', {},
  h('span', { class: `state state-${p.status}` }, capital(p.status)),
  h('div', { class: 'what' }, h('a', { href: `/${kind}/${p.slug}` }, p.title), h('p', {}, p.summary)),
  h('span', {}, capital(p.difficulty)),
  h('span', { class: 'minutes' }, minutes(p.estimatedMinutes)))));

export async function lessonPage({ params: [slug] }) {
  const lesson = await api('GET', `/api/learn/${slug}`);
  const el = h('article', { class: 'page lesson' },
    h('h1', {}, lesson.title),
    h('p', { class: 'facts' }, h('span', { class: `state state-${lesson.status}` }, capital(lesson.status)),
      h('a', { href: '/learn' }, lesson.track), lesson.minutes && h('span', {}, `About ${lesson.minutes} minutes to read`)),
    markdown(lesson.text),
    lesson.checks.length > 0 && h('section', {}, h('h2', {}, 'Check yourself'), h('ol', { class: 'checks' }, lesson.checks.map((c, i) => check(c, i + 1)))),
    lesson.drills.length > 0 && h('section', {}, h('h2', {}, 'Drills'), itemList('drills', lesson.drills)),
    lesson.problems.length > 0 && h('section', {}, h('h2', {}, 'Full problems that use this'), itemList('problems', lesson.problems)),
    h('nav', { class: 'lesson-nav', 'aria-label': 'Lessons' },
      lesson.previous && h('a', { href: `/learn/${lesson.previous.slug}` }, `Previous: ${lesson.previous.title}`),
      lesson.next && h('a', { href: `/learn/${lesson.next.slug}` }, `Next: ${lesson.next.title}`)));
  return { title: lesson.title, el };
}
