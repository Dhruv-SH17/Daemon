import { notesTab } from './debugging.js';
import { createEditor } from './editor.js';
import { countdown } from './mock.js';
import { inDays, timerDialog } from './review-later.js';
import { RESULT_STATUS, resultView } from './results.js';
import { api, capital, codeBlock, confirmDialog, formatDate, h, markdown, plural, splitter, tabs, toast, topicName } from './util.js';

const load = (key) => { try { return JSON.parse(localStorage.getItem(key)); } catch { return null; } };
const save = (key, value) => { try { localStorage.setItem(key, JSON.stringify(value)); } catch { /* storage is full or off */ } };

// Saves code to the server a moment after each change. localStorage holds unsaved edits in case the server is down.
function autosave({ id, base: path, problem, editor, label, banner, signal }) {
  const key = `draft:${id}`;
  const url = `${path}/draft`;
  let base = problem.draft?.at ?? null; // which saved draft this tab's code is based on
  let saved = problem.draft?.code ?? problem.starter;
  let text = saved; // kept here because the editor is destroyed when the page closes
  let timer, running = false, conflict = false;

  async function flush(force = false) {
    clearTimeout(timer);
    if (running || conflict) return;
    running = true;
    try {
      while (text !== saved || force) {
        label.textContent = 'Saving…';
        const code = text;
        ({ at: base } = await api('PUT', url, { code, base, force }));
        saved = code;
        force = false;
      }
      localStorage.removeItem(key);
      label.textContent = 'Saved';
      label.title = '';
    } catch (e) {
      label.textContent = 'Not saved';
      label.title = e.message;
      if (e.status === 409) showConflict(e.body.draft);
      else if (e.status === 0 && !signal.aborted) timer = setTimeout(flush, 5000);
      else toast(`Your code couldn't be saved. ${e.message}`);
    } finally {
      running = false;
    }
  }

  function showConflict(draft) {
    if (signal.aborted) return;
    conflict = true;
    const done = () => { conflict = false; banner.replaceChildren(); };
    banner.replaceChildren(h('div', { class: 'conflict', role: 'alert' },
      h('p', {}, 'This code was changed in another tab.'),
      h('button', { type: 'button', onclick: () => { done(); flush(true); } }, 'Keep this version'),
      h('button', { type: 'button', onclick: () => {
        done();
        base = draft?.at ?? null;
        saved = draft?.code ?? problem.starter;
        editor.setText(saved);
        flush();
      } }, "Use the other tab's version")));
  }

  function changed(newText) {
    text = newText;
    save(key, { code: text, at: Date.now() });
    if (conflict) return;
    label.textContent = 'Saving…';
    clearTimeout(timer);
    timer = setTimeout(flush, 800);
  }

  addEventListener('pagehide', () => {
    if (running || conflict || text === saved) return;
    const code = text;
    api('PUT', url, { code, base }, { keepalive: true }).then((r) => { base = r.at; saved = code; }, () => {});
  }, { signal });
  signal.addEventListener('abort', () => flush());

  const local = load(key);
  const restored = local && local.at > (base ?? 0) && local.code !== saved ? local.code : null;
  return { flush, changed, restored };
}

// A stopwatch that only runs while the page is open.
function stopwatch(id, signal) {
  const key = `timer:${id}`;
  let { elapsed = 0, running = false } = load(key) ?? {};
  let since = Date.now();
  const total = () => elapsed + (running ? Date.now() - since : 0);
  const store = () => { if (total()) save(key, { elapsed: total(), running }); else localStorage.removeItem(key); };
  const time = h('span', { class: 'time' });
  const toggle = h('button', { type: 'button', class: 'quiet', onclick: () => {
    elapsed = total();
    running = !running;
    since = Date.now();
    draw();
  } });
  const clear = h('button', { type: 'button', class: 'quiet', onclick: () => { elapsed = 0; running = false; draw(); toggle.focus(); } }, 'Clear');
  function draw() {
    const s = Math.floor(total() / 1000);
    const two = (n) => String(n).padStart(2, '0');
    time.textContent = s >= 3600 ? `${Math.floor(s / 3600)}:${two(Math.floor(s / 60) % 60)}:${two(s % 60)}` : `${two(Math.floor(s / 60))}:${two(s % 60)}`;
    toggle.textContent = running ? 'Pause' : total() ? 'Resume' : 'Start timer';
    time.hidden = clear.hidden = !running && !total();
  }
  const tick = setInterval(() => { if (running) draw(); }, 500);
  signal.addEventListener('abort', () => { clearInterval(tick); store(); });
  addEventListener('pagehide', store, { signal });
  draw();
  return h('div', { class: 'stopwatch', role: 'group', 'aria-label': 'Timer' }, time, toggle, clear);
}

// Also shows drills, debugging exercises and the project's stages, which use the same format.
export async function problemPage({ params: [slug], query, signal, navigate, kind = 'problems' }) {
  const base = `/api/${kind}/${slug}`;
  const id = kind === 'problems' ? slug : `${kind}/${slug}`; // names this page's entries in localStorage
  const problem = await api('GET', base);
  // In a mock interview, code starts from the starter file and everything that would help is hidden.
  const mockId = query.get('mock');
  let mock = mockId && await api('GET', `/api/mocks/${mockId}`);
  if (mock && (mock.finishedAt || !mock.items.some((i) => i.href === `/${kind}/${slug}`))) mock = null;
  // A review also starts from the starter file, and leaves the saved code alone.
  const review = !mock && query.has('review');
  const backToMock = () => navigate(`/mock/${mock.id}`);
  let editorialShown = problem.status === 'solved' && !review;
  let editorial = null;
  const REFERENCE = 'project:reference'; // whether to build a stage on the reference code only
  let judging = false;

  // ---------- Left: tabs ----------

  const status = h('span', {});
  function setStatus(s) {
    problem.status = s;
    status.className = `state state-${s}`;
    status.textContent = capital(s);
  }
  setStatus(problem.status);

  const descriptionTab = () => h('div', {},
    h('h1', {}, problem.title),
    h('p', { class: 'facts' }, !mock && status, h('span', {}, capital(problem.difficulty)),
      problem.estimatedMinutes && h('span', {}, `About ${problem.estimatedMinutes} minutes`),
      h('span', {}, problem.topics.map(topicName).join(', '))),
    !mock && problem.lessons.length > 0 && h('p', { class: 'lesson-links' }, kind === 'drills' ? 'From the lesson: ' : 'Lessons to read first: ',
      problem.lessons.map((l, i) => [i > 0 && ', ', h('a', { href: `/learn/${l.slug}` }, l.title)])),
    markdown(problem.description));

  function hintsTab() {
    const key = `hints:${id}`;
    const all = problem.hints;
    if (!all.length) return h('p', { class: 'muted' }, 'This problem has no hints.');
    const list = h('ol', { class: 'hints', 'aria-live': 'polite' });
    const button = h('button', { type: 'button', onclick: () => { save(key, (load(key) || 0) + 1); draw(); } });
    function draw() {
      const n = Math.min(load(key) || 0, all.length);
      list.replaceChildren(...all.slice(0, n).map((t) => h('li', {}, markdown(t))));
      button.textContent = n ? `Show hint ${n + 1} of ${all.length}` : `Show the first of ${plural(all.length, 'hint')}`;
      button.hidden = n === all.length;
    }
    draw();
    return h('div', {}, h('h2', {}, 'Hints'), list, button);
  }

  const practiceTab = () => h('div', {}, h('h2', {}, 'Related practice'),
    problem.related.length
      ? [h('p', { class: 'muted' }, 'These open in a new tab and need an internet connection.'),
        h('ul', { class: 'links' }, problem.related.map((r) => h('li', {}, h('a', { href: r.url, target: '_blank', rel: 'noopener noreferrer' }, r.title))))]
      : h('p', { class: 'muted' }, 'There are no links for this problem.'));

  function submissionsTab() {
    const box = h('div', {});
    function list() {
      box.replaceChildren(h('h2', {}, 'Submissions'), problem.submissions.length
        ? h('ul', { class: 'submissions' }, problem.submissions.map((s) => h('li', {},
          h('button', { type: 'button', class: 'link', onclick: () => view(s.id) }, `Submission ${s.id}`),
          h('span', { class: s.status === 'accepted' ? 'good' : 'bad' }, RESULT_STATUS[s.status]),
          s.total > 0 && h('span', { class: 'muted' }, `${s.passed} of ${s.total} tests`),
          h('span', { class: 'muted when' }, formatDate(s.at)))))
        : h('p', { class: 'muted' }, 'Nothing submitted yet.'));
    }
    async function view(submission) {
      try {
        const s = await api('GET', `${base}/submissions/${submission}`);
        const back = h('button', { type: 'button', onclick: list }, 'Back to list');
        box.replaceChildren(
          h('div', { class: 'row' }, back, h('button', { type: 'button', onclick: () => {
            editor.setText(s.code);
            editor.focus();
            toast('Loaded into the editor. Press Ctrl+Z to undo.');
          } }, 'Load into editor')),
          h('h2', {}, `Submission ${s.id}, ${formatDate(s.at)}`),
          codeBlock(s.code, { language: problem.language, firstLine: 1 }), resultView(s.result));
        back.focus();
      } catch (e) {
        toast(e.message);
      }
    }
    list();
    return box;
  }

  function editorialTab() {
    const box = h('div', {});
    async function show() {
      try {
        editorial ??= await api('GET', `${base}/editorial`);
        editorialShown = true;
        box.replaceChildren(...[h('h1', {}, kind === 'drills' ? 'Solution' : 'Editorial'), editorial.editorial && markdown(editorial.editorial), h('h2', {}, 'Reference solution'), codeBlock(editorial.solution, { language: problem.language })].filter(Boolean));
      } catch (e) {
        box.replaceChildren(h('p', {}, e.message));
      }
    }
    if (editorialShown) show();
    else {
      box.append(h('h2', {}, kind === 'drills' ? 'Solution' : 'Editorial'),
        h('p', {}, review ? 'Try it from memory first. This tab includes the full solution.' : "You haven't solved this yet. This tab explains the approach and includes the full solution."),
        h('button', { type: 'button', onclick: show }, 'Show the solution anyway'));
    }
    return box;
  }

  // The code that a stage of the project is compiled with.
  function filesTab() {
    const own = problem.files.some((f) => f.from === 'yours');
    return h('div', {}, h('h2', {}, 'Files'),
      h('p', {}, 'These files are beside your code when it\'s compiled. You can include any of them. Earlier stages use your latest accepted code, or the reference code if there\'s none.'),
      own && h('label', { class: 'tick' }, h('input', { type: 'checkbox', checked: Boolean(load(REFERENCE)), onchange: (e) => save(REFERENCE, e.target.checked) }),
        'Use the reference code for every earlier stage, to find out whether a problem is in this stage or before it'),
      problem.files.map((f) => h('details', {},
        h('summary', {}, h('code', {}, f.name), ` ${{ given: 'given to you', yours: 'your code', reference: 'reference code' }[f.from]}`),
        f.slug && h('p', {}, 'From ', h('a', { href: `/project/${f.slug}` }, f.title), f.code === null && ". It's hidden, because you haven't solved that stage yet."),
        f.code !== null && codeBlock(f.code, { firstLine: 1 }))));
  }

  const submissionsLabel = () => (problem.submissions.length ? `Submissions (${problem.submissions.length})` : 'Submissions');
  const left = tabs([
    { id: 'description', label: 'Description', render: descriptionTab },
    ...(problem.notes ? [{ id: 'notes', label: 'Code review', render: () => notesTab(problem, base) }] : []),
    ...(problem.files ? [{ id: 'files', label: 'Files', render: filesTab }] : []),
    ...(mock ? [] : [{ id: 'hints', label: 'Hints', render: hintsTab },
    ...(problem.related.length || kind === 'problems' ? [{ id: 'practice', label: 'Practice', render: practiceTab }] : []),
    { id: 'submissions', label: submissionsLabel(), render: submissionsTab },
    { id: 'editorial', label: kind === 'drills' ? 'Solution' : 'Editorial', render: editorialTab }]),
  ], { drills: 'Drill', debugging: 'Exercise', project: 'Stage' }[kind] ?? 'Problem');

  // ---------- Reviewing it again after a number of days ----------

  const laterButton = h('button', { type: 'button', class: 'quiet', onclick: reviewLater });
  function showTimer() { laterButton.textContent = problem.timer ? `Review ${inDays(problem.timer.due)}` : 'Review later'; }
  showTimer();
  async function reviewLater() {
    const timer = await timerDialog({ title: problem.title, timer: problem.timer, item: { kind, slug } });
    if (timer === undefined) return;
    problem.timer = timer;
    showTimer();
    toast(timer ? `It comes back ${inDays(timer.due)}, under Review.` : 'Timer removed.');
  }

  // ---------- Right: editor and results ----------

  const host = h('div', { class: 'editor' });
  const saveLabel = h('span', { class: 'muted save-state' });
  const banner = h('div', {});
  const results = h('section', { class: 'results', 'aria-label': 'Results', tabindex: 0 },
    h('p', { class: 'muted' }, 'Run checks the sample tests (Ctrl+Enter). Submit checks them all (Ctrl+Shift+Enter).'));
  let drafts;
  const ownKey = mock ? `mock:${mock.id}:${id}` : review && `review:${id}`; // code kept only in this browser
  const editor = createEditor({ parent: host, language: problem.language, text: (ownKey ? load(ownKey) : problem.draft?.code) ?? problem.starter, onChange: () => drafts.changed(editor.text()) });
  drafts = ownKey ? { flush() {}, changed: (code) => save(ownKey, code), restored: null } : autosave({ id, base, problem, editor, label: saveLabel, banner, signal });
  if (drafts.restored !== null) editor.setText(drafts.restored);
  signal.addEventListener('abort', () => editor.destroy());

  const runButton = h('button', { type: 'button', title: 'Ctrl+Enter', onclick: () => judge('run') }, 'Run');
  const submitButton = h('button', { type: 'button', class: 'primary', title: 'Ctrl+Shift+Enter', onclick: () => judge('submit') }, 'Submit');

  async function judge(mode) {
    if (judging) return;
    judging = true;
    // Not `disabled`, which would drop keyboard focus.
    for (const b of [runButton, submitButton]) b.setAttribute('aria-disabled', 'true');
    const seconds = h('span', { 'aria-hidden': 'true' });
    const start = Date.now();
    const clock = setInterval(() => { seconds.textContent = ` ${Math.round((Date.now() - start) / 1000)} s`; }, 1000);
    results.replaceChildren(h('p', { role: 'status' }, mode === 'run' ? 'Compiling and running the sample tests…' : 'Compiling and running all the tests…', seconds));
    drafts.flush();
    let view;
    try {
      const r = await api('POST', `${base}/judge`, { code: editor.text(), mode, ...(mock && { mock: mock.id }), ...(problem.files && load(REFERENCE) && { reference: true }) });
      if (r.submission) {
        problem.submissions.unshift(r.submission);
        problem.timer = r.timer;
        showTimer();
        if (!mock) left.setLabel('submissions', submissionsLabel());
        left.refresh('submissions');
      }
      if (mode === 'submit' && r.status === 'accepted') {
        editorialShown = true;
        if (review) localStorage.removeItem(ownKey); // so the next review starts afresh
        setStatus('solved');
        left.refresh('editorial');
      } else if (problem.status === 'new' && r.status !== 'judge_error') setStatus('attempted');
      view = resultView(r, { mode, jump: editor.jumpTo });
      if (mock && r.counted === false) view.prepend(h('p', { class: 'bad' }, 'Time ran out before this was sent, so it doesn\'t count.'));
      if (mode === 'submit' && r.status === 'accepted' && !mock) {
        view.querySelector('h2').after(h('p', {}, h('button', { type: 'button', class: 'link', onclick: () => left.open('editorial') }, kind === 'drills' ? 'Compare with the solution' : 'Compare with the editorial'),
          kind === 'drills' && problem.lessons.map((l) => [' or ', h('a', { href: `/learn/${l.slug}` }, 'go back to the lesson')]),
          kind === 'project' && [' or ', h('a', { href: '/project' }, 'go back to the project')]));
        if (!problem.timer) view.querySelector('h2').after(h('p', {}, h('button', { type: 'button', class: 'link', onclick: reviewLater }, 'Test yourself on this again later')));
      }
    } catch (e) {
      view = h('p', { class: 'message' }, e.message);
    }
    clearInterval(clock);
    judging = false;
    for (const b of [runButton, submitButton]) b.removeAttribute('aria-disabled');
    if (signal.aborted) return;
    results.replaceChildren(view);
    results.scrollTop = 0;
    view.querySelector('h2')?.setAttribute('role', 'alert'); // announce the outcome
    if (matchMedia('(max-width: 860px)').matches) results.scrollIntoView({ block: 'start' });
  }

  document.addEventListener('keydown', (e) => {
    if (!(e.ctrlKey || e.metaKey) || document.querySelector('dialog[open]')) return;
    if (e.key === 'Enter') {
      e.preventDefault();
      e.stopPropagation(); // the editor would add a line
      if (!e.repeat) judge(e.shiftKey ? 'submit' : 'run');
    } else if (e.key.toLowerCase() === 's' && !e.shiftKey) {
      e.preventDefault();
      drafts.flush();
    }
  }, { signal, capture: true });

  async function resetCode() {
    if (await confirmDialog({ title: 'Go back to the starter code?', text: 'This replaces the code in the editor. Your past submissions are kept.', action: 'Replace my code' })) {
      editor.setText(problem.starter);
      editor.focus();
    }
  }

  const right = h('div', { class: 'pane work' });
  right.append(
    h('div', { class: 'toolbar' }, mock
      ? h('div', { class: 'stopwatch' }, countdown(mock.deadline, signal, backToMock), h('a', { href: `/mock/${mock.id}` }, 'Back to the interview'))
      : [stopwatch(id, signal), review && h('a', { href: '/review' }, 'Back to review')], saveLabel, !mock && laterButton,
      h('button', { type: 'button', class: 'quiet', onclick: resetCode }, 'Reset code'), runButton, submitButton),
    banner, host,
    splitter({ container: right, vertical: true, variable: '--editor', key: 'split:results', initial: 62, label: 'Resize the editor and results', min: 25, max: 85 }),
    results);
  const el = h('div', { class: 'split' });
  el.append(h('div', { class: 'pane' }, left.list, left.panel),
    splitter({ container: el, variable: '--left', key: 'split:problem', initial: 42, label: 'Resize the description and editor', min: 22, max: 75 }),
    right);
  return { title: problem.title, el, wide: true };
}
