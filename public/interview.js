import { readiness, startInterview } from './roadmap.js';
import { createEditor } from './editor.js';
import { countdown } from './mock.js';
import { RESULT_STATUS, resultView } from './results.js';
import { claudePanel, claudeResults } from './claude-interview.js';
import { api, codeBlock, confirmDialog, formatDate, h, issueList, markdown, plural, splitter, toast, topicName } from './util.js';

// Code is kept in this browser until it's submitted. Puzzles use the same pages, with the parts that `puzzle` adds.
const INTERVIEW = { noun: 'interview', key: 'interview:', api: '/api/interviews', page: '/mock/changing', home: ['/mock', 'All mock interviews'] };
const PUZZLE = { noun: 'puzzle', key: 'puzzle:', api: '/api/puzzles', page: '/puzzles', home: ['/puzzles', 'All puzzles'], puzzle: true };

// The section of the mock interviews page about interviews whose requirements change.
export async function interviewList({ navigate, placed }) {
  const { interviews, attempts, issues } = await api('GET', '/api/interviews');
  const active = attempts.find((a) => !a.finishedAt);
  const past = attempts.filter((a) => a.finishedAt);
  const at = (i) => placed.find((p) => p.type === 'changing' && p.id === i.slug);
  return h('section', {},
    h('h2', {}, 'Interviews that change as you go'),
    h('p', {}, 'One piece of code, and an interviewer who keeps changing what it has to do. You build on your own code each time, so early choices matter. What comes next stays hidden until you get there.'),
    active && h('p', {}, h('a', { class: 'button primary', href: `/mock/changing/${active.id}` }, `Continue: ${active.title}`)),
    interviews.length > 0 && h('ul', { class: 'problem-list mocks' }, interviews.map((i) => h('li', {},
      h('div', { class: 'what' }, h('strong', {}, i.title), h('p', {}, i.summary),
        h('p', { class: 'muted' }, `${i.minutes} minutes. ${i.topics.map(topicName).join(', ')}${at(i) ? `. ${readiness(at(i))}` : ''}`)),
      h('button', { type: 'button', disabled: Boolean(active), onclick: () => startInterview({ type: 'changing', id: i.slug, title: i.title }, at(i), navigate), 'aria-label': `Start: ${i.title}` }, 'Start')))),
    past.length > 0 && [h('h3', {}, 'Past attempts'),
      h('ul', { class: 'submissions' }, past.map((a) => h('li', {},
        h('a', { href: `/mock/changing/${a.id}` }, a.title), h('span', {}, `${a.solved} of ${plural(a.reached, 'part')} solved`), h('span', { class: 'muted when' }, formatDate(a.startedAt)))))],
    issueList(issues));
}

const open = async (kind, page) => {
  const interview = await api('GET', `${kind.api}/${page.params[0]}`);
  return interview.finishedAt ? report(interview, kind, page) : live(interview, page, kind);
};
export const interviewPage = (page) => open(INTERVIEW, page);
export const puzzlePage = (page) => open(PUZZLE, page);

// What to know before a puzzle, with links to the lessons that teach it.
export const knowList = (know) => h('ul', { class: 'know' }, know.map((k) => h('li', {}, markdown(k.what),
  k.lessons.length > 0 && h('p', { class: 'muted' }, 'Learn it in ', k.lessons.map((l, i) => [i > 0 && ', ', h('a', { href: `/learn/${l.slug}` }, l.title), l.status === 'done' && ' (done)'])))));

// What the interviewer said about the parts of a puzzle that the prompt leaves open.
const clarified = (list) => h('dl', { class: 'clarify' }, list.map((c) => [h('dt', {}, markdown(c.q)), h('dd', {}, markdown(c.a))]));

const quote = (text) => (text ? h('blockquote', { class: 'answer' }, text) : h('p', { class: 'muted' }, "You didn't write an answer."));

function live(interview, { signal, navigate, query }, kind) {
  const base = `${kind.api}/${interview.id}`;
  const here = `${kind.page}/${interview.id}`;
  const index = interview.rounds.length - 1;
  const round = interview.rounds[index];
  const key = `${kind.key}${interview.id}:${index}`;
  const withClaude = query.has('claude');
  const reload = () => { if (!signal.aborted) navigate(withClaude ? `${here}?claude` : here); };
  let { solved } = round;
  let judging = false;

  // ---------- Left: what the interviewer has said ----------

  // The answer is saved a moment after each change, and before anything that ends the round.
  const note = h('span', { class: 'muted', role: 'status' }, round.answer ? 'Saved' : '');
  let saved = round.answer;
  let text = round.answer; // kept here because the page may close before the last save
  let timer;
  async function saveAnswer() {
    clearTimeout(timer);
    if (text === saved) return;
    const answer = text;
    try {
      await api('POST', `${base}/answer`, { round: index, answer }, { keepalive: true });
      saved = answer;
      note.textContent = text === saved ? 'Saved' : '';
    } catch (e) {
      note.textContent = `Not saved. ${e.message}`;
    }
  }
  const answer = h('textarea', { rows: 5, maxlength: 5000, oninput: () => {
    text = answer.value;
    note.textContent = '';
    clearTimeout(timer);
    timer = setTimeout(saveAnswer, 800);
  }, onblur: saveAnswer }, round.answer);
  signal.addEventListener('abort', saveAnswer);
  addEventListener('pagehide', saveAnswer, { signal });

  const hints = h('ol', { class: 'hints', 'aria-live': 'polite' }, round.hints.map((t) => h('li', {}, markdown(t))));
  const hintButton = h('button', { type: 'button', hidden: !round.hintsLeft, onclick: async () => {
    try {
      const r = await api('POST', `${base}/hint`, {});
      hints.replaceChildren(...r.hints.map((t) => h('li', {}, markdown(t))));
      hintButton.hidden = !r.hintsLeft;
    } catch (e) {
      toast(e.message);
    }
  } }, 'Ask for a hint');

  // A puzzle's prompt leaves things out on purpose. The answers appear only when the user asks.
  let { asked } = round;
  const askBox = h('div', { 'aria-live': 'polite' }, asked && clarified(round.clarify));
  const askButton = kind.puzzle && h('button', { type: 'button', hidden: asked, onclick: async () => {
    try {
      const r = await api('POST', `${base}/clarify`, {});
      asked = true;
      askBox.replaceChildren(clarified(r.clarify));
      askButton.hidden = true;
    } catch (e) {
      toast(e.message);
    }
  } }, "Hear the interviewer's answers");

  async function next() {
    if (!solved && !(await confirmDialog({
      title: 'Move on without solving this part?',
      text: interview.last ? `This is the last part, so the ${kind.noun} will end.` : "You'll carry on from a working version instead of your own code.", action: 'Move on',
    }))) return;
    try {
      await saveAnswer();
      await api('POST', `${base}/next`, { round: index });
      reload();
    } catch (e) {
      toast(e.message);
      if (e.status === 409) reload();
    }
  }
  const nextText = () => (!solved ? 'Move on without solving it' : interview.last ? `Finish the ${kind.noun}` : 'Hear what changes next');
  const nextButton = h('button', { type: 'button', class: solved ? 'primary' : '', onclick: next }, nextText());

  async function finish(ask) {
    if (ask && !(await confirmDialog({ title: `End the ${kind.noun} now?`, text: "You'll see the solutions, and can no longer change your answers.", action: 'End it' }))) return;
    try {
      await saveAnswer();
      await api('POST', `${base}/finish`, {});
      reload();
    } catch (e) {
      toast(e.message);
    }
  }

  const left = h('div', { class: 'pane' }, h('div', { class: 'tab-panel', tabindex: 0, role: 'region', 'aria-label': 'Interviewer' }, h('div', {},
    h('h1', {}, interview.title),
    kind.puzzle && claudePanel(interview.id, withClaude && index === 0),
    kind.puzzle && h('details', { open: index === 0 }, h('summary', {}, 'What to know first'), knowList(interview.know)),
    interview.rounds.slice(0, -1).map((r, i) => h('details', {}, h('summary', {}, `Part ${i + 1}: ${r.title}`), markdown(r.prompt), r.clarify && clarified(r.clarify), h('p', {}, h('strong', {}, r.ask)), quote(r.answer))),
    h('h2', {}, `Part ${index + 1}: ${round.title}`),
    h('p', { class: 'muted' }, `Aim for ${round.minutes} minutes.`),
    round.given && h('p', {}, "You didn't solve the last part, so the editor has a working version of it. Read it before you change it."),
    markdown(round.prompt),
    kind.puzzle && [h('h3', {}, 'What would you ask?'),
      h('p', {}, "Some details are missing on purpose. Decide what you need to know, and note it below. Then hear the interviewer's answers: the tests depend on them."), askBox, h('div', { class: 'row' }, askButton)],
    h('h3', {}, 'Before you write any code'),
    h('label', { class: 'answer-box' }, markdown(round.ask), answer), note,
    h('p', { class: 'muted' }, 'Say it aloud first, then note the main points. You\'ll compare them with a good answer at the end.'),
    hints, h('div', { class: 'row' }, hintButton, nextButton))));

  // ---------- Right: editor and results ----------

  const host = h('div', { class: 'editor' });
  const results = h('section', { class: 'results', 'aria-label': 'Results', tabindex: 0 },
    h('p', { class: 'muted' }, 'Run checks the sample tests (Ctrl+Enter). Submit checks them all, including what earlier parts asked for (Ctrl+Shift+Enter).'));
  // Claude reads this copy when it gives the interview. The browser's own copy is the one that comes back after a reload.
  let draftTimer;
  const saveDraft = () => { clearTimeout(draftTimer); return api('PUT', `${base}/draft`, { round: index, code: editor.text() }).catch(() => {}); };
  const editor = createEditor({ parent: host, text: localStorage.getItem(key) ?? interview.code, onChange: () => {
    try { localStorage.setItem(key, editor.text()); } catch { /* storage is full or off */ }
    if (kind.puzzle) { clearTimeout(draftTimer); draftTimer = setTimeout(saveDraft, 1000); }
  } });
  signal.addEventListener('abort', () => { clearTimeout(draftTimer); editor.destroy(); });
  const runButton = h('button', { type: 'button', title: 'Ctrl+Enter', onclick: () => judge('run') }, 'Run');
  const submitButton = h('button', { type: 'button', class: 'primary', title: 'Ctrl+Shift+Enter', onclick: () => judge('submit') }, 'Submit');

  async function judge(mode) {
    if (judging) return;
    judging = true;
    for (const b of [runButton, submitButton]) b.setAttribute('aria-disabled', 'true'); // not `disabled`, which would drop keyboard focus
    results.replaceChildren(h('p', { role: 'status' }, mode === 'run' ? 'Compiling and running the sample tests…' : 'Compiling and running all the tests…'));
    let view;
    try {
      const r = await api('POST', `${base}/judge`, { code: editor.text(), mode });
      view = resultView(r, { mode, jump: editor.jumpTo });
      if (kind.puzzle && !asked && r.status !== 'accepted') view.prepend(h('p', {}, "You haven't heard the interviewer's answers yet. The tests depend on them."));
      if (r.counted === false) view.prepend(h('p', { class: 'bad' }, "This part ended before the code was sent, so it doesn't count."));
      else if (mode === 'submit' && r.status === 'accepted' && !r.saveError) {
        solved = true;
        nextButton.textContent = nextText();
        nextButton.className = 'primary';
        view.querySelector('h2').after(h('p', {}, h('button', { type: 'button', onclick: next }, nextText())));
      }
    } catch (e) {
      view = h('p', { class: 'message' }, e.message);
    }
    judging = false;
    for (const b of [runButton, submitButton]) b.removeAttribute('aria-disabled');
    if (signal.aborted) return;
    results.replaceChildren(view);
    results.scrollTop = 0;
    view.querySelector('h2')?.setAttribute('role', 'alert'); // announce the outcome
  }
  document.addEventListener('keydown', (e) => {
    if (e.key !== 'Enter' || !(e.ctrlKey || e.metaKey) || document.querySelector('dialog[open]')) return;
    e.preventDefault();
    e.stopPropagation(); // the editor would add a line
    if (!e.repeat) judge(e.shiftKey ? 'submit' : 'run');
  }, { signal, capture: true });

  async function resetCode() {
    if (await confirmDialog({ title: 'Go back to the code this part began with?', text: 'This replaces the code in the editor.', action: 'Replace my code' })) {
      editor.setText(interview.code);
      editor.focus();
    }
  }

  const right = h('div', { class: 'pane work' });
  right.append(
    h('div', { class: 'toolbar' }, h('div', { class: 'stopwatch' }, interview.deadline ? countdown(interview.deadline, signal, () => finish(false)) : h('span', { class: 'muted' }, 'No clock'), h('button', { type: 'button', class: 'quiet', onclick: () => finish(true) }, `End ${kind.noun}`)),
      h('button', { type: 'button', class: 'quiet', onclick: resetCode }, 'Reset code'), runButton, submitButton),
    host,
    splitter({ container: right, vertical: true, variable: '--editor', key: 'split:results', initial: 62, label: 'Resize the editor and results', min: 25, max: 85 }),
    results);
  const el = h('div', { class: 'split' });
  el.append(left, splitter({ container: el, variable: '--left', key: 'split:problem', initial: 42, label: 'Resize the interviewer and editor', min: 22, max: 75 }), right);
  return { title: interview.title, el, wide: true };
}

// ---------- Afterwards ----------

function report(interview, kind, { navigate }) {
  for (const k of Object.keys(localStorage)) if (k.startsWith(`${kind.key}${interview.id}:`)) localStorage.removeItem(k); // the server has what was submitted
  const lessons = new Map(interview.rounds.filter((r) => !r.solved).flatMap((r) => r.lessons).map((l) => [l.slug, l.title]));

  const part = (r, i) => {
    const minutes = Math.max(1, Math.round((r.endedAt - r.startedAt) / 60000));
    const last = r.submissions.at(-1);
    return h('section', { class: 'part' },
      h('h2', {}, `Part ${i + 1}: ${r.title}`),
      h('p', { class: 'facts' }, h('span', { class: r.solved ? 'good' : 'bad' }, r.solved ? 'Solved' : 'Not solved'),
        h('span', {}, `${plural(minutes, 'minute')}, aiming for ${r.minutes}`), h('span', {}, plural(r.submissions.length, 'submission')),
        r.hints.length > 0 && h('span', {}, plural(r.hints.length, 'hint')),
        !r.solved && last && h('span', {}, last.total ? `${last.passed} of ${plural(last.total, 'test')} passed` : RESULT_STATUS[last.status])),
      h('details', {}, h('summary', {}, 'What was asked'), markdown(r.prompt), r.clarify && clarified(r.clarify)),
      markdown(`**${r.ask}**`),
      h('div', { class: 'columns' },
        h('div', {}, h('h3', {}, 'You said'), quote(r.answer)),
        h('div', {}, h('h3', {}, 'A good answer covers'), h('ul', {}, r.points.map((p) => h('li', {}, markdown(p)))))),
      r.code && h('details', {}, h('summary', {}, r.solved ? 'Your code' : 'Your last submission'), codeBlock(r.code, { firstLine: 1 })),
      h('details', {}, h('summary', {}, 'Editorial and reference solution'), markdown(r.editorial), codeBlock(r.solution)));
  };
  const el = h('div', { class: 'page lesson' },
    h('h1', {}, interview.title),
    h('p', { class: 'tally' }, h('strong', {}, `${interview.solved} of ${plural(interview.reached, 'part')} solved`)),
    h('p', { class: 'muted' }, `${formatDate(interview.startedAt)}. ${interview.minutes ? `Finished in ${Math.max(1, Math.round((interview.finishedAt - interview.startedAt) / 60000))} of ${interview.minutes} minutes.` : 'Taken without a clock.'}`),
    interview.unreached > 0 && h('p', {}, `The interviewer had ${plural(interview.unreached, 'more change', 'more changes')} in mind. Try again to find out what.`),
    lessons.size > 0 && h('section', {}, h('h2', {}, 'Lessons to go over'),
      h('ul', {}, [...lessons].map(([slug, title]) => h('li', {}, h('a', { href: `/learn/${slug}` }, title))))),
    kind.puzzle && claudeResults(interview, () => navigate(`${kind.page}/${interview.id}`)),
    interview.rounds.map(part),
    h('p', {}, h('a', { href: kind.home[0] }, kind.home[1])));
  return { title: interview.title, el };
}
