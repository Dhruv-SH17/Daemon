import { interviewList } from './interview.js';
import { readiness, startInterview } from './roadmap.js';
import { api, capital, confirmDialog, formatDate, h, markdown, plural, shuffled, toast } from './util.js';

// Shows the time left, and calls `onEnd` once when it runs out.
export function countdown(deadline, signal, onEnd) {
  const el = h('span', { class: 'time', role: 'timer' });
  let ended = false;
  function draw() {
    const s = Math.max(0, Math.ceil((deadline - Date.now()) / 1000));
    const two = (n) => String(n).padStart(2, '0');
    el.textContent = `${s >= 3600 ? `${Math.floor(s / 3600)}:${two(Math.floor(s / 60) % 60)}` : Math.floor(s / 60)}:${two(s % 60)} left`;
    el.classList.toggle('bad', s < 300);
    if (!s && !ended) { ended = true; clearInterval(tick); setTimeout(onEnd, 500); }
  }
  const tick = setInterval(draw, 500);
  signal.addEventListener('abort', () => clearInterval(tick));
  draw();
  return el;
}

const score = (m) => [m.questions && `${m.questionsRight} of ${plural(m.questions, 'question')} right`,
  m.exercises && `${m.exercisesSolved} of ${plural(m.exercises, 'exercise')} solved`].filter(Boolean).join(', ');

export async function mockHome({ navigate }) {
  const [{ kinds, mocks }, { interviews: placed }] = await Promise.all([api('GET', '/api/mocks'), api('GET', '/api/learn')]);
  const changing = await interviewList({ navigate, placed });
  const active = mocks.find((m) => !m.finishedAt);
  const at = (k) => placed.find((i) => i.type === 'mock' && i.id === k.id);
  const past = mocks.filter((m) => m.finishedAt);
  const el = h('div', { class: 'page' },
    h('h1', {}, 'Mock interviews'),
    h('p', {}, "The clock keeps running once you start. Hints and solutions are hidden, code starts from the starter file, and answers are marked at the end. Talk through your thinking aloud as you go: it's half of what an interviewer listens to."),
    h('p', {}, 'The ', h('a', { href: '/roadmap' }, 'roadmap'), ' shows when to take each one. After a real interview, ', h('a', { href: '/interviews' }, 'log what you were asked'), '.'),
    active && h('p', {}, h('a', { class: 'button primary', href: `/mock/${active.id}` }, `Continue: ${active.title}`)),
    h('ul', { class: 'problem-list mocks' }, kinds.map((k) => h('li', {},
      h('div', { class: 'what' }, h('strong', {}, k.title), h('p', {}, k.summary), at(k) && h('p', { class: 'muted' }, readiness(at(k)))),
      h('button', { type: 'button', disabled: Boolean(active), onclick: () => startInterview({ type: 'mock', ...k }, at(k), navigate), 'aria-label': `Start: ${k.title}` }, 'Start')))),
    changing,
    h('section', {}, h('h2', {}, 'Behavioural questions'),
      h('p', {}, 'Write down your stories, and practise telling them against the clock.'),
      h('p', {}, h('a', { class: 'button', href: '/mock/stories' }, 'Stories and practice'))),
    h('section', {}, h('h2', {}, 'Real interviews'),
      h('p', {}, 'After an interview, write down what you were asked and how it went. The site finds the lessons to go over.'),
      h('p', {}, h('a', { class: 'button', href: '/interviews' }, 'Your real interviews'))),
    past.length > 0 && h('section', {}, h('h2', {}, 'Past interviews'),
      h('ul', { class: 'submissions' }, past.map((m) => h('li', {},
        h('a', { href: `/mock/${m.id}` }, m.title), h('span', {}, score(m)), h('span', { class: 'muted when' }, formatDate(m.startedAt)))))));
  return { title: 'Mock interviews', el };
}

const codeStatus = (r) => (!r ? 'Not submitted' : r.status === 'accepted' ? 'Solved' : r.total ? `${r.passed} of ${plural(r.total, 'test')} passed` : "Didn't compile");

export async function mockPage({ params: [id], signal, navigate }) {
  const mock = await api('GET', `/api/mocks/${id}`);
  const over = Boolean(mock.finishedAt);
  const page = `/mock/${id}`;

  async function finish(ask) {
    if (ask && !(await confirmDialog({ title: 'Finish now?', text: 'Your answers will be marked and you can no longer change them.', action: 'Finish' }))) return;
    try {
      await api('POST', `/api/mocks/${id}/finish`, {});
      if (!signal.aborted) navigate(page);
    } catch (e) {
      toast(e.message);
    }
  }

  function codeItem(item, n) {
    return h('li', { class: 'check' },
      h('p', {}, h('strong', {}, `${n}. `), h('a', { href: over ? item.href : `${item.href}?mock=${id}` }, item.title),
        h('span', { class: 'muted' }, ` ${capital(item.difficulty)}, about ${item.estimatedMinutes} minutes`)),
      h('p', { class: item.result?.status === 'accepted' ? 'good' : over ? 'bad' : 'muted' }, codeStatus(item.result)));
  }

  function openQuestion(item, index) {
    const note = h('span', { class: 'muted', role: 'status' }, item.answer === null ? '' : 'Saved');
    async function send(answer) {
      try {
        ({ answer: item.answer } = await api('POST', `/api/mocks/${id}/answer`, { index, answer }));
        note.textContent = 'Saved';
        return true;
      } catch (e) {
        note.textContent = `Not saved. ${e.message}`;
        return false;
      }
    }
    if (item.options) {
      return [h('fieldset', { class: 'mock-options' }, h('legend', { class: 'visually-hidden' }, `Answers to question ${index + 1}`),
        shuffled(item.options.keys(), `${id}:${index}`).map((i) => h('label', { class: 'option' },
          h('input', { type: 'radio', name: `q${index}`, checked: item.answer === i, onchange: () => send(i) }), markdown(item.options[i])))), note];
    }
    const input = h('input', { type: 'text', autocomplete: 'off', value: item.answer === null ? '' : String(Number(item.answer.toPrecision(8))),
      oninput: () => { note.textContent = 'Not saved yet'; }, onchange: () => { if (input.value.trim()) send(input.value); } });
    return h('form', { onsubmit: (e) => { e.preventDefault(); if (input.value.trim()) send(input.value); } },
      h('label', { class: 'field' }, h('span', {}, `Your answer${item.unit ? ` (${item.unit})` : ''}`), input), h('button', { type: 'submit' }, 'Save'), note);
  }

  function markedQuestion(item) {
    const shown = (v) => (v === null ? 'No answer' : item.options ? item.options[v] : `${Number(v.toPrecision(6))} ${item.unit}`);
    const answer = item.options ? item.result.correctIndex : item.result.answer;
    return [
      h('p', { class: `tag ${item.correct ? 'good' : 'bad'}` }, item.correct ? 'Correct' : item.answer === null ? 'Not answered' : 'Wrong'),
      item.answer !== null && !item.correct && h('div', {}, h('p', { class: 'muted' }, 'Your answer'), markdown(shown(item.answer))),
      h('div', {}, h('p', { class: 'muted' }, 'Correct answer'), markdown(shown(answer))),
      h('details', {}, h('summary', {}, 'Explanation'), markdown(item.result.explanation)),
    ];
  }

  const items = mock.items.map((item, i) => {
    if (item.missing) return h('li', { class: 'check muted' }, `${i + 1}. This item no longer exists.`);
    if (item.type === 'drill' || item.type === 'problem') return codeItem(item, i + 1);
    return h('li', { class: over ? 'check marked-check' : 'check' }, markdown(`**${i + 1}.** ${item.question}`), over ? markedQuestion(item) : openQuestion(item, i));
  });
  const el = h('div', { class: 'page lesson' },
    h('h1', {}, mock.title),
    over
      ? [h('p', { class: 'tally' }, h('strong', {}, score(mock))),
        h('p', { class: 'muted' }, `${formatDate(mock.startedAt)}. Finished in ${Math.max(1, Math.round((mock.finishedAt - mock.startedAt) / 60000))} of ${mock.minutes} minutes.`),
        mock.revisit.length > 0 && h('section', {}, h('h2', {}, 'Lessons to go over'),
          h('ul', {}, mock.revisit.map((l) => h('li', {}, h('a', { href: `/learn/${l.slug}` }, l.title), h('span', { class: 'muted' }, `, ${l.misses} missed`)))))]
      : h('div', { class: 'mock-bar' }, countdown(mock.deadline, signal, () => finish(false)), h('button', { type: 'button', onclick: () => finish(true) }, 'Finish')),
    h('ol', { class: 'checks' }, items),
    over && h('p', {}, h('a', { href: '/mock' }, 'All mock interviews')));
  return { title: mock.title, el };
}
