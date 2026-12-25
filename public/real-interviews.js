import { api, confirmDialog, h, plural } from './util.js';

const DRAFT = 'real-interview:'; // unsaved text is kept in this browser
const ROUNDS = ['Phone screen', 'Online test', 'Technical', 'System design', 'Final'];
const RESULTS = [['well', 'Well', 'Went well'], ['partly', 'Partly', 'Went partly well'], ['badly', 'Badly', 'Went badly']];
const SHOWN = 8; // topics in the summary before the rest are folded away
const today = () => { const d = new Date(); return `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, '0')}-${String(d.getDate()).padStart(2, '0')}`; };
const longDate = (date) => new Date(`${date}T12:00`).toLocaleDateString('en-GB', { weekday: 'long', day: 'numeric', month: 'long', year: 'numeric' });
const load = (key) => { try { return JSON.parse(localStorage.getItem(key)); } catch { return null; } };
const forget = (key) => { try { localStorage.removeItem(key); } catch { /* storage is off */ } };
let fields = 0; // gives each question's radio buttons a name of their own

export async function realInterviewsPage({ signal, navigate }) {
  const { interviews, topics, lessons } = await api('GET', '/api/real-interviews');
  const titles = new Map(lessons.map((l) => [l.slug, l.title]));
  const byTitle = [...lessons].sort((a, b) => a.title.localeCompare(b.title));
  const show = (id) => { if (!signal.aborted) navigate(`/interviews${id ? `#interview-${id}` : ''}`); };

  // ---------- One question in the form ----------

  // Lessons are suggested as the question is typed, until it's saved. After that they're the user's own choice.
  function questionBox(from, { changed, remove }) {
    const state = { suggested: [], removed: [], added: [...(from?.lessons ?? [])], auto: !from?.lessons, ...from };
    const known = (slugs) => slugs.filter((s) => titles.has(s));
    const chosen = () => [...new Set(known([...state.suggested.filter((s) => !state.removed.includes(s)), ...state.added]))];
    const text = h('textarea', { rows: 2, maxlength: 2000 }, state.text ?? '');
    const note = h('textarea', { rows: 1, maxlength: 1000 }, state.note ?? '');
    const name = `result-${++fields}`;
    const radios = RESULTS.map(([value]) => h('input', { type: 'radio', name, value, checked: state.result === value }));
    const legend = h('legend', {});
    const chips = h('ul', { class: 'chips' });
    const status = h('span', { class: 'visually-hidden', role: 'status' });
    const picker = h('select', {}, h('option', { value: '' }, 'Choose a lesson'), byTitle.map((l) => h('option', { value: l.slug }, l.title)));
    const result = () => radios.find((r) => r.checked)?.value ?? '';
    const isEmpty = () => !text.value.trim() && !note.value.trim() && !result() && !state.added.length;

    // An empty question is left out when the interview is saved, so it needs nothing filled in.
    const require = () => { for (const el of [text, radios[0]]) el.required = !isEmpty(); };
    function draw() {
      const slugs = chosen();
      chips.replaceChildren(...slugs.map((slug, i) => h('li', {}, titles.get(slug), h('button', { type: 'button', class: 'quiet', 'aria-label': `Remove the lesson ${titles.get(slug)}`, onclick: () => {
        state.added = state.added.filter((s) => s !== slug);
        if (state.suggested.includes(slug)) state.removed.push(slug);
        update();
        (chips.querySelectorAll('button')[Math.min(i, slugs.length - 2)] ?? picker).focus();
      } }, '×'))));
      chips.hidden = !slugs.length;
    }
    function update() { draw(); require(); changed(); }
    function add() {
      const slug = picker.value;
      if (!slug) return;
      state.removed = state.removed.filter((s) => s !== slug);
      if (!state.added.includes(slug)) state.added.push(slug);
      picker.value = '';
      update();
    }

    let timer, asked = from ? text.value : '', latest = Promise.resolve();
    function suggest() {
      clearTimeout(timer);
      const now = text.value;
      if (!state.auto || now === asked) return latest;
      asked = now;
      latest = (async () => {
        try {
          const found = (await api('POST', '/api/real-interviews/suggest', { text: now })).lessons;
          if (asked !== now || signal.aborted) return; // the question has changed again, or the page has
          state.suggested = found;
          status.textContent = found.length ? `${plural(chosen().length, 'lesson')} suggested` : '';
          update();
        } catch {
          if (asked === now) asked = null; // it's tried again when the question changes or is saved
        }
      })();
      return latest;
    }
    text.addEventListener('input', () => { clearTimeout(timer); timer = setTimeout(suggest, 500); });
    text.addEventListener('change', suggest);
    signal.addEventListener('abort', () => clearTimeout(timer));

    const el = h('fieldset', { class: 'asked', oninput: require }, legend,
      h('label', { class: 'answer-box' }, 'What they asked', text),
      h('fieldset', { class: 'sets results-row' }, h('legend', {}, 'How did it go?'), RESULTS.map(([, label], i) => h('label', {}, radios[i], label))),
      h('label', { class: 'answer-box' }, 'Note ', h('span', { class: 'muted' }, '(optional)'), note),
      h('div', {}, h('p', { class: 'muted' }, state.auto ? "Lessons. Some are suggested once you've typed the question. Remove any that don't fit." : 'Lessons'), chips, status,
        h('div', { class: 'row' }, h('label', { class: 'field' }, h('span', {}, 'Add a lesson'), picker), h('button', { type: 'button', onclick: add }, 'Add'))),
      h('p', {}, h('button', { type: 'button', class: 'quiet', onclick: () => remove(isEmpty()) }, 'Remove this question')));
    draw();
    require();
    if (state.auto && text.value && !state.suggested.length) { asked = null; suggest(); } // from a draft that had none yet
    return {
      el, text, isEmpty, suggest,
      number: (n) => { legend.textContent = `Question ${n}`; },
      draft: () => ({ ...state, text: text.value, note: note.value, result: result() }),
      value: () => ({ text: text.value, note: note.value, result: result(), lessons: chosen() }),
    };
  }

  // ---------- The form ----------

  function form(entry) {
    const key = `${DRAFT}${entry?.id ?? 'new'}`;
    const draft = load(key);
    const from = draft ?? entry ?? {};
    const firm = h('input', { type: 'text', required: true, maxlength: 100, value: from.firm ?? '' });
    const date = h('input', { type: 'date', required: true, min: '2000-01-01', max: today(), value: from.date ?? today() });
    const round = h('input', { type: 'text', required: true, maxlength: 100, list: 'rounds', value: from.round ?? '' });
    const notes = h('textarea', { rows: 3, maxlength: 5000 }, from.notes ?? '');
    const list = h('div', { class: 'asked-list' });
    const problem = h('p', { class: 'bad', role: 'alert' });
    const base = draft?.base ?? entry;
    let boxes = [];

    function keep() {
      try {
        localStorage.setItem(key, JSON.stringify({ firm: firm.value, date: date.value, round: round.value, notes: notes.value, base, questions: boxes.map((b) => b.draft()) }));
      } catch { /* storage is full or off */ }
    }
    const number = () => boxes.forEach((b, i) => b.number(i + 1));
    function add(question) {
      const box = questionBox(question, { changed: keep, remove: async (empty) => {
        if (!empty && !(await confirmDialog({ title: 'Remove this question?', text: "What you've written about it will be lost.", action: 'Remove', danger: true }))) return;
        const at = boxes.indexOf(box);
        boxes = boxes.filter((b) => b !== box);
        box.el.remove();
        number();
        keep();
        (boxes[Math.min(at, boxes.length - 1)]?.text ?? more).focus();
      } });
      boxes.push(box);
      list.append(box.el);
      number();
      return box;
    }
    const more = h('button', { type: 'button', onclick: () => add().text.focus() }, 'Add a question');
    const save = h('button', { type: 'submit', class: 'primary' }, 'Save the interview');
    (from.questions ?? [undefined]).forEach((q) => add(q));

    return h('form', { class: 'story-form log-form', 'aria-label': entry ? `Edit ${entry.firm}, ${entry.round}` : 'Log an interview', oninput: keep, onsubmit: async (e) => {
      e.preventDefault();
      if (save.disabled) return;
      save.disabled = true;
      problem.textContent = '';
      try {
        const asked = boxes.filter((b) => !b.isEmpty());
        await Promise.all(asked.map((b) => b.suggest()));
        const body = { firm: firm.value, date: date.value, round: round.value, notes: notes.value, questions: asked.map((b) => b.value()) };
        const { id } = await (entry ? api('PUT', `/api/real-interviews/${entry.id}`, { ...body, base }) : api('POST', '/api/real-interviews', body));
        forget(key);
        show(id);
      } catch (err) {
        keep();
        problem.textContent = `Not saved. ${err.message}${err.status ? '' : " What you've written is kept in this browser."}`;
        save.disabled = false;
      }
    } },
    draft && h('p', { class: 'muted' }, "This has changes that you haven't saved."),
    h('div', { class: 'log-top' },
      h('label', { class: 'answer-box' }, 'Firm', firm), h('label', { class: 'answer-box' }, 'Date', date), h('label', { class: 'answer-box' }, 'Round', round)),
    h('datalist', { id: 'rounds' }, ROUNDS.map((r) => h('option', { value: r }))),
    list, h('p', {}, more),
    h('label', { class: 'answer-box' }, 'Notes on the whole interview ', h('span', { class: 'muted' }, '(optional)'), notes),
    problem,
    h('div', { class: 'row' }, save, h('button', { type: 'button', onclick: () => { forget(key); show(entry?.id); } }, draft ? 'Discard changes' : 'Cancel')));
  }

  // ---------- The log ----------

  async function remove(entry) {
    if (!(await confirmDialog({ title: `Delete ${entry.firm}, ${entry.round}?`, text: "The questions and notes go with it. This can't be undone.", action: 'Delete', danger: true }))) return;
    try {
      await api('DELETE', `/api/real-interviews/${entry.id}`, {});
      forget(`${DRAFT}${entry.id}`);
      show();
    } catch (e) {
      const el = document.getElementById(`interview-${entry.id}`);
      el.querySelector('.bad[role="alert"]')?.remove();
      el.append(h('p', { class: 'bad', role: 'alert' }, `Not deleted. ${e.message}`));
    }
  }
  const links = (slugs) => slugs.filter((s) => titles.has(s)).map((s, i) => [i > 0 && ', ', h('a', { href: `/learn/${s}` }, titles.get(s))]);
  function entryView(entry) {
    const name = `${entry.firm}, ${entry.round}`;
    const el = h('article', { class: 'logged', id: `interview-${entry.id}` },
      h('div', { class: 'title-row' }, h('h3', {}, `${entry.firm}: ${entry.round}`),
        h('div', { class: 'row' },
          h('button', { type: 'button', 'aria-label': `Edit ${name}`, onclick: () => { const f = form(entry); el.replaceWith(f); f.scrollIntoView({ block: 'start' }); f.querySelector('input').focus({ preventScroll: true }); } }, load(`${DRAFT}${entry.id}`) ? 'Continue editing' : 'Edit'),
          h('button', { type: 'button', class: 'quiet', 'aria-label': `Delete ${name}`, onclick: () => remove(entry) }, 'Delete'))),
      h('p', { class: 'muted' }, longDate(entry.date)),
      entry.notes && h('p', { class: 'answer' }, entry.notes),
      entry.questions.length > 0 && h('ol', {}, entry.questions.map((q) => h('li', {},
        h('p', { class: 'answer' }, q.text),
        h('p', {}, h('strong', { class: `went-${q.result}` }, RESULTS.find(([v]) => v === q.result)?.[2]), q.lessons.some((s) => titles.has(s)) && ['. Lessons: ', links(q.lessons)]),
        q.note && h('p', { class: 'answer muted' }, q.note)))));
    return el;
  }

  function summary() {
    const asked = interviews.flatMap((i) => i.questions);
    const count = (result) => asked.filter((q) => q.result === result).length;
    const table = (list) => h('div', { class: 'table-wrap' }, h('table', { class: 'topics' },
      h('thead', {}, h('tr', {}, ['Lesson', 'Times', ...RESULTS.map(([, label]) => label)].map((t) => h('th', { scope: 'col' }, t)))),
      h('tbody', {}, list.map((t) => h('tr', {}, h('th', { scope: 'row' }, h('a', { href: `/learn/${t.slug}` }, t.title)), [t.times, t.well, t.partly, t.badly].map((n) => h('td', {}, n)))))));
    return h('section', {}, h('h2', {}, 'What came up'),
      h('p', {}, `${plural(asked.length, 'question')} in ${plural(interviews.length, 'interview')}. `, `${count('well')} went well, ${count('partly')} partly well and ${count('badly')} badly.`),
      topics.length > 0 && table(topics.slice(0, SHOWN)),
      topics.length > SHOWN && h('details', { class: 'story-end' }, h('summary', {}, `${topics.length - SHOWN} more`), table(topics.slice(SHOWN))));
  }

  const editor = h('div', {});
  const start = h('button', { type: 'button', class: 'primary', onclick: () => { write(); editor.querySelector('input').focus(); } }, 'Log an interview');
  const write = () => { start.hidden = true; editor.replaceChildren(h('h2', {}, 'New interview'), form(null)); };
  if (load(`${DRAFT}new`)) write();

  const el = h('div', { class: 'page lesson' },
    h('h1', {}, 'Real interviews'),
    h('p', {}, 'After each interview, write down what you were asked while you still remember it. The site finds the lessons to go over, and shows which topics keep coming up.'),
    h('p', {}, start), editor,
    interviews.some((i) => i.questions.length) && summary(),
    interviews.length > 0 && h('section', {}, h('h2', {}, 'Your interviews'), interviews.map(entryView)));
  if (location.hash) setTimeout(() => document.getElementById(location.hash.slice(1))?.scrollIntoView());
  return { title: 'Real interviews', el };
}
