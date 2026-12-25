import { api, bar, byName, capital, DIFFICULTIES, formatDate, h, issueList, markdown, plural, select, topicName } from './util.js';

const isWrong = (q) => q.attempts.length > 0 && !q.attempts.at(-1).correct;
const SETS = {
  unanswered: ['Not answered yet', (q) => !q.attempts.length],
  wrong: ['Wrong last time', isWrong],
  all: ['All questions', () => true],
};

function shuffle(items) {
  const a = [...items];
  for (let i = a.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    [a[i], a[j]] = [a[j], a[i]];
  }
  return a;
}

// `ids` is a list with commas, from the interview plan.
function choose(questions, { topic, difficulty, only, id, ids }) {
  if (id) return questions.filter((q) => q.id === id);
  if (ids) return questions.filter((q) => ids.split(',').includes(q.id) && SETS[only][1](q));
  return questions.filter((q) => (!topic || q.topic === topic) && (!difficulty || q.difficulty === difficulty) && SETS[only][1](q));
}

export async function questionHome({ query, navigate }) {
  const { questions, issues } = await api('GET', '/api/mcq');
  const topics = [...new Set(questions.map((q) => q.topic))].sort(byName);
  const f = {
    topic: topics.includes(query.get('topic')) ? query.get('topic') : '',
    difficulty: DIFFICULTIES.includes(query.get('difficulty')) ? query.get('difficulty') : '',
    only: 'unanswered',
  };
  const counts = Object.fromEntries(Object.keys(SETS).map((k) => [k, h('span', { class: 'muted num' })]));
  const start = h('button', { type: 'submit', class: 'primary' });

  function update() {
    const params = new URLSearchParams(Object.entries({ topic: f.topic, difficulty: f.difficulty }).filter(([, v]) => v));
    history.replaceState(history.state, '', params.size ? `/questions?${params}` : '/questions');
    for (const only of Object.keys(SETS)) counts[only].textContent = choose(questions, { ...f, only }).length;
    const n = Number(counts[f.only].textContent);
    start.textContent = n ? `Start ${plural(n, 'question')}` : 'No questions match';
    start.disabled = !n;
  }

  const el = h('div', { class: 'page' },
    h('h1', {}, 'Multiple choice'),
    h('form', { class: 'practice-form', onsubmit: (e) => {
      e.preventDefault();
      navigate(`/questions/practise?${new URLSearchParams(Object.entries(f).filter(([, v]) => v))}`);
    } },
    h('div', { class: 'filters' },
      select('Topic', f.topic, [['', 'All topics'], ...topics.map((t) => [t, topicName(t)])], (v) => { f.topic = v; update(); }),
      select('Difficulty', f.difficulty, [['', 'Any'], ...DIFFICULTIES.map((d) => [d, capital(d)])], (v) => { f.difficulty = v; update(); })),
    h('fieldset', { class: 'sets' }, h('legend', {}, 'Which questions'), Object.entries(SETS).map(([k, [label]]) => h('label', {},
      h('input', { type: 'radio', name: 'only', value: k, checked: k === f.only, onchange: () => { f.only = k; update(); } }),
      h('span', {}, label), counts[k]))),
    start),
    topics.length > 0 && h('section', {}, h('h2', {}, 'Answered by topic'),
      h('ul', { class: 'progress-list' }, topics.map((t) => {
        const qs = questions.filter((q) => q.topic === t);
        const done = qs.filter((q) => q.attempts.length).length;
        return h('li', {}, h('a', { href: `/questions/practise?topic=${t}&only=${done < qs.length ? 'unanswered' : 'all'}` }, topicName(t)),
          bar(done, qs.length), h('span', { class: 'num' }, `${done} of ${qs.length}`));
      }))),
    issueList(issues));
  update();
  return { title: 'Multiple choice', el };
}

// The options in the given order. `answer` is null until the question has been answered.
function optionList(q, order, answer, onpick) {
  return h('ol', { class: 'options' }, order.map((index, i) => {
    const text = markdown(q.options[index], 'prose option-text');
    const number = h('span', { class: 'key', 'aria-hidden': 'true' }, i + 1);
    if (!answer) return h('li', {}, h('button', { type: 'button', class: 'option', onclick: () => onpick(index) }, number, text));
    const right = index === answer.correctIndex;
    const chosen = index === answer.choice;
    const tag = right ? (chosen ? 'Your answer, correct' : 'Correct answer') : chosen ? 'Your answer, wrong' : '';
    return h('li', {}, h('div', { class: `option done ${right ? 'right' : chosen ? 'wrong' : ''}` }, number,
      h('div', {}, tag && h('p', { class: 'tag' }, tag), text, answer.whys[index] && markdown(answer.whys[index], 'prose why'))));
  }));
}

const explanation = (answer) => h('section', { class: 'explanation' }, h('h2', {}, 'Explanation'), markdown(answer.explanation),
  answer.lessons.length > 0 && h('p', { class: 'lesson-links' }, 'Learn more: ', answer.lessons.map((l, i) => [i > 0 && ', ', h('a', { href: `/learn/${l.slug}` }, l.title)])));

export async function practise({ query, signal }) {
  const { questions } = await api('GET', '/api/mcq');
  const f = Object.fromEntries(query);
  if (!Object.hasOwn(SETS, f.only)) f.only = 'all';
  const set = shuffle(choose(questions, f));
  const el = h('div', { class: 'page practice' });
  const results = new Map(); // question id -> answered correctly
  let at = 0, answer = null, order = [], busy = false;

  const verdict = h('p', { class: 'verdict-line', role: 'status' });
  const keys = h('span', { class: 'muted keys' });
  const next = h('button', { type: 'button', onclick: () => advance() });
  const footer = h('div', { class: 'practice-bar' }, verdict, keys, next);

  function draw() {
    const q = set[at];
    const last = at === set.length - 1;
    next.textContent = answer ? (last ? 'Finish' : 'Next question') : (last ? 'Skip and finish' : 'Skip');
    next.className = answer ? 'primary' : '';
    keys.textContent = answer ? 'Enter for next' : 'Press 1 to 4 to answer';
    verdict.textContent = answer ? (answer.correct ? 'Correct' : 'Wrong') : '';
    verdict.className = `verdict-line ${answer ? (answer.correct ? 'good' : 'bad') : ''}`;
    el.replaceChildren(
      h('p', { class: 'facts' }, h('span', {}, `Question ${at + 1} of ${set.length}`), h('span', {}, topicName(q.topic)), h('span', {}, capital(q.difficulty)),
        h('a', { href: '/questions' }, 'Stop')),
      h('h1', { class: 'visually-hidden' }, `Question ${at + 1}`),
      markdown(q.question, 'prose question'),
      optionList(q, order, answer, pick),
      answer ? explanation(answer) : '',
      footer);
  }
  function open(i) {
    at = i;
    answer = null;
    order = shuffle([0, 1, 2, 3]);
    draw();
    scrollTo(0, 0);
  }
  async function pick(index) {
    if (busy || answer) return;
    busy = true;
    const q = set[at];
    try {
      const a = await api('POST', `/api/mcq/${q.id}/answer`, { choice: index });
      if (signal.aborted) return;
      answer = a;
      results.set(q.id, a.correct);
      draw();
      next.focus({ preventScroll: true });
    } catch (e) {
      verdict.textContent = `Not saved. ${e.message}`;
      verdict.className = 'verdict-line bad';
    } finally {
      busy = false;
    }
  }
  function advance() {
    if (busy) return;
    if (at < set.length - 1) {
      open(at + 1);
      document.getElementById('main').focus({ preventScroll: true });
    } else finish();
  }
  function finish() {
    at = set.length;
    const right = [...results.values()].filter(Boolean).length;
    const wrong = results.size - right;
    const again = h('a', { href: '/questions' }, 'Choose more questions');
    el.replaceChildren(h('div', {},
      h('h1', {}, results.size ? `${right} of ${results.size} right` : 'No questions answered'),
      results.size > 0 && results.size < set.length && h('p', { class: 'muted' }, `You skipped ${set.length - results.size}.`),
      wrong > 0 && h('p', {}, `${plural(wrong, 'question')} ${wrong === 1 ? 'is' : 'are'} in your `, h('a', { href: '/wrong' }, 'wrong answers'), ' to go over again.'),
      h('p', {}, again)));
    scrollTo(0, 0);
    again.focus();
  }

  document.addEventListener('keydown', (e) => {
    if (e.ctrlKey || e.metaKey || e.altKey || at >= set.length) return;
    // Holding Enter down must not answer a question and then skip past the explanation.
    if (e.key === 'Enter' && e.repeat) return void e.preventDefault();
    if (e.key === 'Enter' && e.target.closest('button, a, summary')) return; // the browser clicks it
    if (/^[1-4]$/.test(e.key) && !answer) { e.preventDefault(); pick(order[Number(e.key) - 1]); }
    else if (e.key === 'Enter' && answer) { e.preventDefault(); advance(); }
  }, { signal });

  if (set.length) open(0);
  else {
    el.append(h('h1', {}, 'No questions here'),
      h('p', {}, f.only === 'unanswered' && questions.length ? "You've answered every question in this set." : 'No questions match this choice.'),
      h('p', {}, h('a', { href: '/questions' }, 'Choose different questions')));
  }
  return { title: 'Practice', el };
}

export async function wrongAnswers() {
  const { questions } = await api('GET', '/api/mcq');
  const latest = (a, b) => b.attempts.at(-1).at - a.attempts.at(-1).at;
  const missed = questions.filter(isWrong).sort(latest);
  const fixed = questions.filter((q) => !isWrong(q) && q.attempts.some((a) => !a.correct)).sort(latest);

  function item(q, canRetry) {
    const body = h('div', { class: 'review' });
    const times = q.attempts.filter((a) => !a.correct).length;
    // The first line of the question that isn't inside a code block.
    const title = (q.question.replace(/```[\s\S]*?```/g, '').split('\n').find((l) => l.trim()) ?? topicName(q.topic)).replace(/`|\*\*/g, '');
    async function open() {
      if (body.children.length) return;
      try {
        const a = await api('GET', `/api/mcq/${q.id}/answer`);
        const choice = a.attempts.findLast((x) => !x.correct)?.choice;
        body.replaceChildren(markdown(q.question, 'prose question'), optionList(q, [0, 1, 2, 3], { ...a, choice }), explanation(a),
          h('h2', {}, 'History'),
          h('ul', { class: 'history' }, a.attempts.map((x) => h('li', {}, h('span', { class: x.correct ? 'good' : 'bad' }, x.correct ? 'Right' : 'Wrong'), `, ${formatDate(x.at)}`))));
      } catch (e) {
        body.replaceChildren(h('p', {}, e.message));
      }
    }
    return h('li', {},
      h('details', { ontoggle: (e) => { if (e.target.open) open(); } },
        h('summary', {}, h('span', { class: 'summary-text' }, title),
          h('span', { class: 'muted' }, `${topicName(q.topic)}, wrong ${times === 1 ? 'once' : times === 2 ? 'twice' : `${times} times`}`)),
        body),
      canRetry && h('a', { href: `/questions/practise?id=${q.id}`, 'aria-label': `Retry: ${title}` }, 'Retry'));
  }

  const el = h('div', { class: 'page' },
    h('h1', {}, 'Wrong answers'),
    missed.length
      ? [h('p', {}, `${plural(missed.length, 'question')} to go over again. Each one leaves this list when you next answer it correctly.`),
        h('p', {}, h('a', { class: 'button primary', href: '/questions/practise?only=wrong' }, missed.length === 1 ? 'Retry it' : `Retry all ${missed.length}`)),
        h('ul', { class: 'wrong-list' }, missed.map((q) => item(q, true)))]
      : h('p', { class: 'muted' }, fixed.length ? 'Nothing left to go over.' : 'Questions you get wrong are listed here.'),
    fixed.length > 0 && h('section', {}, h('h2', {}, 'Since answered correctly'), h('ul', { class: 'wrong-list' }, fixed.map((q) => item(q, false)))));
  return { title: 'Wrong answers', el };
}
