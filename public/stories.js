import { api, confirmDialog, formatDate, h, plural, select, toast } from './util.js';

const DRAFT = 'story:'; // unsaved text is kept in this browser
const TARGET = [60, 150]; // seconds: long enough to say something, short enough to be asked more
const FIELDS = [
  ['situation', 'Situation', 2, 'What was going on, and why did it matter? Two or three sentences.'],
  ['action', 'What you did', 6, 'Your own decisions and the reasons for them. This should be over half of the story.'],
  ['result', 'Result', 2, 'What changed? Give a number if you have one.'],
  ['lesson', "What you'd do differently", 2, 'What you learned, and how you use it now.'],
];
const RATINGS = [[1, 'Poor'], [2, 'Fair'], [3, 'Good']];
const minutes = (s) => `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`;
const words = (text) => text.split(/\s+/).filter(Boolean).length;
const load = (key) => { try { return JSON.parse(localStorage.getItem(key)); } catch { return null; } };

export async function storiesPage({ signal, navigate }) {
  const { themes, questions, stories, practice, next } = await api('GET', '/api/stories');
  const reload = () => { if (!signal.aborted) navigate('/mock/stories'); };
  const themeTitle = new Map(themes.map((t) => [t.id, t.title]));
  const needStory = themes.filter((t) => t.id !== 'motivation');
  const missing = needStory.filter((t) => !stories.some((s) => s.themes.includes(t.id)));

  // ---------- Practice ----------

  const box = h('div', {});
  let clock;
  signal.addEventListener('abort', () => clearInterval(clock));
  const byId = (id) => questions.find((q) => q.id === id);

  function ask(q) {
    clearInterval(clock);
    const start = h('button', { type: 'button', class: 'primary', onclick: () => answer(q) }, 'Start the clock');
    box.replaceChildren(
      h('p', { class: 'muted' }, themeTitle.get(q.theme)),
      h('p', { class: 'question' }, h('strong', {}, q.question)),
      h('div', { class: 'row' }, start, h('button', { type: 'button', onclick: () => { ask(another(q)); box.querySelector('button').focus(); } }, 'Another question')));
  }
  // Goes through the rest in a random order.
  let queue = [];
  function another(q) {
    if (!queue.length) queue = questions.filter((x) => x.id !== q.id).sort(() => Math.random() - 0.5);
    return queue.pop();
  }

  function answer(q) {
    const began = Date.now();
    const seconds = () => Math.min(3600, Math.round((Date.now() - began) / 1000));
    const time = h('span', { class: 'time', role: 'timer' }, '0:00');
    clock = setInterval(() => {
      time.textContent = minutes(seconds());
      time.classList.toggle('bad', seconds() > TARGET[1]);
    }, 250);
    const stop = h('button', { type: 'button', class: 'primary', onclick: () => { clearInterval(clock); mark(q, seconds()); } }, "I've finished");
    box.replaceChildren(
      h('p', { class: 'question' }, h('strong', {}, q.question)),
      h('p', {}, 'Answer aloud, standing up if you can. Aim for about two minutes.'),
      h('div', { class: 'row' }, time, stop));
    stop.focus();
  }

  function mark(q, seconds) {
    let rating = null;
    let story = null;
    const note = h('textarea', { rows: 2, maxlength: 2000 });
    const save = h('button', { type: 'button', class: 'primary', disabled: true, onclick: async () => {
      save.disabled = true;
      try {
        await api('POST', '/api/stories/practice', { question: q.id, story, seconds, rating, note: note.value });
        reload();
      } catch (e) {
        toast(e.message);
        save.disabled = false;
      }
    } }, 'Save');
    const length = seconds < TARGET[0] ? 'That was short. Did you say what you did, and why?' : seconds > TARGET[1] ? 'That was long. What could you leave until they ask?' : 'A good length.';
    const heading = h('h3', { tabindex: -1 }, `${minutes(seconds)}. ${length}`);
    box.replaceChildren(
      h('p', { class: 'question' }, h('strong', {}, q.question)), heading,
      h('p', {}, 'A good answer covers:'), h('ul', {}, q.points.map((p) => h('li', {}, p))),
      h('p', {}, h('strong', {}, 'Avoid: '), q.avoid),
      stories.length > 0 && h('p', {}, select('Story you told', '', [['', 'None of these'], ...stories.map((s) => [String(s.id), s.title])], (v) => { story = v ? Number(v) : null; })),
      h('fieldset', { class: 'sets' }, h('legend', {}, 'How did it go?'), RATINGS.map(([value, text]) =>
        h('label', {}, h('input', { type: 'radio', name: 'rating', value, onchange: () => { rating = value; save.disabled = false; } }), text))),
      h('label', { class: 'answer-box' }, 'What to change next time', note),
      h('div', { class: 'row story-end' }, save, h('button', { type: 'button', onclick: () => ask(byId(next)) }, "Don't save")));
    heading.focus();
  }
  ask(byId(next));

  // ---------- Stories ----------

  function form(story) {
    const key = `${DRAFT}${story?.id ?? 'new'}`;
    const draft = load(key);
    const from = draft ?? story ?? {};
    const title = h('input', { type: 'text', maxlength: 120, value: from.title ?? '' });
    const areas = Object.fromEntries(FIELDS.map(([k, , rows]) => [k, h('textarea', { rows, maxlength: k === 'action' ? 6000 : 3000 }, from[k] ?? '')]));
    const boxes = needStory.map((t) => h('input', { type: 'checkbox', value: t.id, checked: (from.themes ?? []).includes(t.id) }));
    const length = h('p', { class: 'muted', role: 'status' });
    const values = () => ({
      title: title.value, themes: boxes.filter((b) => b.checked).map((b) => b.value),
      ...Object.fromEntries(FIELDS.map(([k]) => [k, areas[k].value])), base: draft?.base ?? story?.updatedAt,
    });
    function measure() {
      const n = FIELDS.reduce((sum, [k]) => sum + words(areas[k].value), 0);
      const share = n ? Math.round((100 * words(areas.action.value)) / n) : 0;
      length.textContent = `${plural(n, 'word')}, about ${minutes(Math.round((n / 140) * 60))} aloud. What you did is ${share}% of it.`;
    }
    const el = h('form', { class: 'story-form', oninput: () => {
      measure();
      try { localStorage.setItem(key, JSON.stringify(values())); } catch { /* storage is full or off */ }
    }, onsubmit: async (e) => {
      e.preventDefault();
      try {
        await (story ? api('PUT', `/api/stories/${story.id}`, values()) : api('POST', '/api/stories', values()));
        localStorage.removeItem(key);
        reload();
      } catch (err) {
        toast(err.message);
      }
    } },
    draft && h('p', { class: 'muted' }, "This has changes that you haven't saved."),
    h('label', { class: 'answer-box' }, 'Title, to remember it by', title),
    FIELDS.map(([k, label, , help]) => h('label', { class: 'answer-box' }, h('strong', {}, label), h('span', { class: 'muted' }, ` ${help}`), areas[k])),
    h('fieldset', { class: 'sets' }, h('legend', {}, 'It could answer questions about'), needStory.map((t, i) => h('label', {}, boxes[i], t.title))),
    length,
    h('div', { class: 'row' }, h('button', { type: 'submit', class: 'primary' }, 'Save the story'),
      h('button', { type: 'button', onclick: () => { localStorage.removeItem(key); reload(); } }, draft ? 'Discard changes' : 'Cancel'),
      story && h('button', { type: 'button', class: 'quiet', onclick: async () => {
        if (!(await confirmDialog({ title: `Delete "${story.title}"?`, text: "This can't be undone.", action: 'Delete', danger: true }))) return;
        try {
          await api('DELETE', `/api/stories/${story.id}`, {});
          localStorage.removeItem(key);
          reload();
        } catch (e) {
          toast(e.message);
        }
      } }, 'Delete')));
    measure();
    return el;
  }
  const editor = h('div', {});
  const open = (story) => { editor.replaceChildren(form(story)); editor.querySelector('input').focus(); editor.scrollIntoView({ block: 'nearest' }); };
  const told = (s) => practice.filter((p) => p.story === s.id).length;
  if (localStorage.getItem(`${DRAFT}new`)) editor.replaceChildren(form(null));

  const el = h('div', { class: 'page lesson' },
    h('h1', {}, 'Behavioural questions'),
    h('p', {}, 'Write five or six true stories, then practise telling them aloud. ', h('a', { href: '/learn/behavioural-interviews' }, 'The lesson'), ' explains what interviewers listen for.'),
    h('section', {}, h('h2', {}, 'Practise'), box),
    h('section', {}, h('h2', {}, 'Your stories'),
      missing.length > 0 && h('p', {}, `${stories.length ? 'Still without a story: ' : 'Aim to cover these: '}${missing.map((t) => t.title.toLowerCase()).join(', ')}. One story can cover several.`),
      stories.length > 0 && h('ul', { class: 'problem-list mocks' }, stories.map((s) => h('li', {},
        h('div', { class: 'what' }, h('strong', {}, s.title),
          h('p', { class: 'muted' }, [s.themes.map((t) => themeTitle.get(t)).join(', '), `About ${minutes(s.seconds)} aloud`, told(s) ? `Told ${plural(told(s), 'time')}` : 'Not told yet'].filter(Boolean).join('. '))),
        h('button', { type: 'button', onclick: () => open(s), 'aria-label': `Open: ${s.title}` }, load(`${DRAFT}${s.id}`) ? 'Continue editing' : 'Open')))),
      h('p', { class: 'story-end' }, h('button', { type: 'button', onclick: () => open(null) }, 'Write a new story')), editor),
    practice.length > 0 && h('section', {}, h('h2', {}, 'Past practice'),
      h('ul', { class: 'submissions' }, practice.slice(-20).reverse().map((p) => h('li', {},
        h('span', {}, byId(p.question)?.question ?? p.question), h('span', {}, `${minutes(p.seconds)}, ${RATINGS.find(([v]) => v === p.rating)[1].toLowerCase()}`),
        h('span', { class: 'muted when' }, formatDate(p.at)), p.note && h('p', { class: 'answer story-note' }, p.note))))));
  return { title: 'Behavioural questions', el };
}
