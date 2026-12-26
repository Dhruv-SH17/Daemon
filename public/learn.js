import { api, capital, h, issueList, markdown, plural, shuffled, toast } from './util.js';
import { withFirms } from './firms.js';
import { noteBox } from './notes.js';
import { readiness, startInterview } from './roadmap.js';

const minutes = (n) => (n ? `${n} min` : '');
const hours = (m) => `${Math.round(m / 60)} hours`;
const time = (items) => items.reduce((sum, x) => sum + (x.estimatedMinutes ?? 20), 0);
const CHECK_MINUTES = 2.5; // as in lib/overview.js
const study = (lessons, drills) => lessons.reduce((sum, l) => sum + (l.minutes ?? 10) + l.checkCount * CHECK_MINUTES, 0) + time(drills);

const interviewRow = (i, navigate) => h('li', { class: 'interview' },
  h('span', { class: `state state-${i.done ? 'done' : 'new'}` }, i.done ? readiness(i) : i.type === 'puzzle' ? 'Puzzle' : 'Interview'),
  h('div', { class: 'what' }, h('strong', {}, i.title), h('p', {}, i.summary)),
  h('span', { class: i.done || i.left ? '' : 'good' }, i.done ? '' : readiness(i)),
  i.type === 'stories' || i.type === 'puzzle' ? h('a', { class: 'button', href: i.type === 'puzzle' ? `/puzzles#${i.id}` : '/mock/stories', 'aria-label': `Open: ${i.title}` }, 'Open')
    : h('button', { type: 'button', onclick: () => startInterview(i, i, navigate), 'aria-label': `Start: ${i.title}` }, 'Start'));

export async function learnHome({ navigate }) {
  const { tracks, stages, interviews, issues } = await api('GET', '/api/learn');
  // Links to a track, such as /roadmap#sql, open the list by topic.
  const byTopic = new URLSearchParams(location.search).get('order') === 'topic' || tracks.some((t) => `#${t.id}` === location.hash);
  const all = stages.flatMap((s) => s.lessons);
  const list = (lessons, placed = []) => h('ol', { class: 'problem-list lessons' }, lessons.map((l) => [h('li', {},
    h('span', { class: `state state-${l.status}` }, capital(l.status)),
    h('div', { class: 'what' }, h('a', { href: `/learn/${l.slug}` }, l.title), h('p', {}, l.summary)),
    h('span', {}, l.drillCount ? `${l.drillsSolved} of ${plural(l.drillCount, 'drill')}` : ''),
    h('span', { class: 'minutes' }, minutes(l.minutes))),
    placed.filter((i) => i.after === l.slug).map((i) => interviewRow(i, navigate))]));
  const links = (kind, items) => items.map((x, i) => [i ? ', ' : '', h('a', { href: `/${kind}/${x.slug}` }, x.title), x.status === 'solved' ? ' (solved)' : '']);
  const stage = (s, i) => h('section', { class: 'track', id: `stage-${s.id}` },
    h('h2', {}, `${i + 1}. ${s.title}`), h('p', {}, s.summary),
    h('p', {}, `${s.lessons.filter((l) => l.status === 'done').length} of ${plural(s.lessons.length, 'lesson')} done. `,
      `About ${hours(study(s.lessons, s.first.drills) + time(s.first.problems))} for the lessons and what to do first, or ${hours(study(s.lessons, s.drills) + time(s.first.problems))} with every drill.`),
    s.first.drills.length + s.first.problems.length > 0 && h('details', { class: 'first' }, h('summary', {}, 'What to do first if time is short'),
      s.first.drills.length > 0 && h('p', {}, h('strong', {}, 'Drills: '), links('drills', s.first.drills)),
      s.first.problems.length > 0 && h('p', {}, h('strong', {}, 'Problems: '), links('problems', s.first.problems))),
    list(s.lessons, interviews));
  const next = all.find((l) => l.status !== 'done');
  const readyFor = (puzzle) => interviews.find((i) => (i.type === 'puzzle') === puzzle && !i.left && !i.done);
  const ready = readyFor(false), puzzle = readyFor(true);
  const heading = h('div', { class: 'title-row' }, h('h1', {}, 'Roadmap'));
  const page = h('div', { class: 'page' },
    heading,
    all.length
      ? h('p', {}, 'Each lesson has a short explanation, a few checks and coding drills. A lesson is done when the checks are right and the drills are solved. The full problems don\'t count towards it. ',
        `${all.filter((l) => l.status === 'done').length} of ${plural(all.length, 'lesson')} done.`)
      : h('p', { class: 'muted' }, 'There are no lessons yet.'),
    next && h('p', {}, h('a', { class: 'button primary', href: `/learn/${next.slug}` }, `${next.status === 'started' ? 'Continue' : 'Start'}: ${next.title}`)),
    ready && h('p', { class: 'good' }, `You're ready for an interview: ${ready.title}.`),
    puzzle && h('p', { class: 'good' }, "You're ready for a puzzle: ", h('a', { href: `/puzzles#${puzzle.id}` }, puzzle.title), '.'),
    h('p', {}, byTopic
      ? ['Lessons by topic. ', h('a', { href: '/roadmap' }, 'Show them in roadmap order')]
      : ['In order for a trading firm interview: the likeliest topics first, and each lesson after the ones it needs. Interviews come once you\'ve covered most of what they ask, so expect a few surprises. Puzzles come once you\'ve covered what they need. ', h('a', { href: '/roadmap?order=topic' }, 'Show them by topic')]),
    byTopic ? tracks.map((t) => h('section', { class: 'track', id: t.id }, h('h2', {}, t.title), h('p', {}, t.summary), list(t.lessons))) : stages.map(stage),
    issueList(issues));
  // The router scrolls to the top first, so go to a linked track afterwards.
  if (location.hash) setTimeout(() => document.getElementById(location.hash.slice(1))?.scrollIntoView());
  const { el, button } = withFirms(page);
  heading.append(button);
  return { title: 'Roadmap', el };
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

export async function lessonPage({ params: [slug], navigate, signal }) {
  const lesson = await api('GET', `/api/learn/${slug}`);
  const state = h('span', {}), left = h('p', { class: 'muted', role: 'status' });
  // Called again after each answer, because the last one can finish the lesson.
  function showProgress(p) {
    state.className = `state state-${p.status}`;
    state.textContent = capital(p.status);
    const checks = p.checkCount - p.checksRight, drills = p.drillCount - p.drillsSolved;
    left.textContent = p.status === 'done' ? 'You\'ve finished this lesson.'
      : `To finish this lesson: ${[checks && `${plural(checks, 'question')} to get right`, drills && `${plural(drills, 'drill')} to solve`].filter(Boolean).join(' and ')}.`;
    if (lesson.problems.length) left.textContent += ' The full problems are extra practice and don\'t count towards it.';
  }
  async function answer(c, value) {
    const reply = await api('POST', `/api/checks/${c.id}/answer`, { answer: value });
    showProgress(reply.progress);
    return reply;
  }
  showProgress(lesson);
  const el = h('article', { class: 'page lesson' },
    h('h1', {}, lesson.title),
    h('p', { class: 'facts' }, state,
      h('a', { href: '/roadmap' }, lesson.track), lesson.minutes && h('span', {}, `About ${lesson.minutes} minutes to read`)),
    left,
    markdown(lesson.text),
    noteBox(slug, lesson.note, signal),
    lesson.checks.length > 0 && h('section', {}, h('h2', {}, 'Check yourself'), h('ol', { class: 'checks' }, lesson.checks.map((c, i) => check(c, i + 1, { send: (value) => answer(c, value) })))),
    lesson.drills.length > 0 && h('section', {}, h('h2', {}, 'Drills'), itemList('drills', lesson.drills)),
    lesson.problems.length > 0 && h('section', {}, h('h2', {}, 'Full problems that use this'), itemList('problems', lesson.problems)),
    lesson.interviews.length > 0 && h('section', {}, h('h2', {}, `Next on the roadmap: ${new Intl.ListFormat('en-GB').format([...new Set(lesson.interviews.map((i) => (i.type === 'puzzle' ? 'a puzzle' : 'an interview')))])}`), h('ol', { class: 'problem-list lessons' }, lesson.interviews.map((i) => interviewRow(i, navigate)))),
    h('nav', { class: 'lesson-nav', 'aria-label': 'Lessons' },
      lesson.previous && h('a', { href: `/learn/${lesson.previous.slug}` }, `Previous: ${lesson.previous.title}`),
      lesson.next && h('a', { href: `/learn/${lesson.next.slug}` }, `Next: ${lesson.next.title}`)));
  return { title: lesson.title, el };
}
