import { readiness, startInterview } from './roadmap.js';
import { createEditor } from './editor.js';
import { countdown } from './mock.js';
import { RESULT_STATUS, resultView } from './results.js';
import { api, codeBlock, confirmDialog, formatDate, h, issueList, markdown, plural, splitter, toast, topicName } from './util.js';

const KEY = 'interview:'; // code is kept in this browser until it's submitted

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

export async function interviewPage(page) {
  const interview = await api('GET', `/api/interviews/${page.params[0]}`);
  return interview.finishedAt ? report(interview) : live(interview, page);
}

const quote = (text) => (text ? h('blockquote', { class: 'answer' }, text) : h('p', { class: 'muted' }, "You didn't write an answer."));

function live(interview, { signal, navigate }) {
  const base = `/api/interviews/${interview.id}`;
  const here = `/mock/changing/${interview.id}`;
  const index = interview.rounds.length - 1;
  const round = interview.rounds[index];
  const key = `${KEY}${interview.id}:${index}`;
  const reload = () => { if (!signal.aborted) navigate(here); };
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

  async function next() {
    if (!solved && !(await confirmDialog({
      title: 'Move on without solving this part?',
      text: interview.last ? 'This is the last part, so the interview will end.' : "You'll carry on from a working version instead of your own code.", action: 'Move on',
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
  const nextText = () => (!solved ? 'Move on without solving it' : interview.last ? 'Finish the interview' : 'Hear what changes next');
  const nextButton = h('button', { type: 'button', class: solved ? 'primary' : '', onclick: next }, nextText());

  async function finish(ask) {
    if (ask && !(await confirmDialog({ title: 'End the interview now?', text: "You'll see the solutions, and can no longer change your answers.", action: 'End it' }))) return;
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
    interview.rounds.slice(0, -1).map((r, i) => h('details', {}, h('summary', {}, `Part ${i + 1}: ${r.title}`), markdown(r.prompt), h('p', {}, h('strong', {}, r.ask)), quote(r.answer))),
    h('h2', {}, `Part ${index + 1}: ${round.title}`),
    h('p', { class: 'muted' }, `Aim for ${round.minutes} minutes.`),
    round.given && h('p', {}, "You didn't solve the last part, so the editor has a working version of it. Read it before you change it."),
    markdown(round.prompt),
    h('h3', {}, 'Before you write any code'),
    h('label', { class: 'answer-box' }, markdown(round.ask), answer), note,
    h('p', { class: 'muted' }, 'Say it aloud first, then note the main points. You\'ll compare them with a good answer at the end.'),
    hints, h('div', { class: 'row' }, hintButton, nextButton))));

  // ---------- Right: editor and results ----------

  const host = h('div', { class: 'editor' });
  const results = h('section', { class: 'results', 'aria-label': 'Results', tabindex: 0 },
    h('p', { class: 'muted' }, 'Run checks the sample tests (Ctrl+Enter). Submit checks them all, including what earlier parts asked for (Ctrl+Shift+Enter).'));
  const editor = createEditor({ parent: host, text: localStorage.getItem(key) ?? interview.code, onChange: () => {
    try { localStorage.setItem(key, editor.text()); } catch { /* storage is full or off */ }
  } });
  signal.addEventListener('abort', () => editor.destroy());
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
    h('div', { class: 'toolbar' }, h('div', { class: 'stopwatch' }, countdown(interview.deadline, signal, () => finish(false)), h('button', { type: 'button', class: 'quiet', onclick: () => finish(true) }, 'End interview')),
      h('button', { type: 'button', class: 'quiet', onclick: resetCode }, 'Reset code'), runButton, submitButton),
    host,
    splitter({ container: right, vertical: true, variable: '--editor', key: 'split:results', initial: 62, label: 'Resize the editor and results', min: 25, max: 85 }),
    results);
  const el = h('div', { class: 'split' });
  el.append(left, splitter({ container: el, variable: '--left', key: 'split:problem', initial: 42, label: 'Resize the interviewer and editor', min: 22, max: 75 }), right);
  return { title: interview.title, el, wide: true };
}

// ---------- Afterwards ----------

function report(interview) {
  for (const k of Object.keys(localStorage)) if (k.startsWith(`${KEY}${interview.id}:`)) localStorage.removeItem(k); // the server has what was submitted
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
      h('details', {}, h('summary', {}, 'What was asked'), markdown(r.prompt)),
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
    h('p', { class: 'muted' }, `${formatDate(interview.startedAt)}. Finished in ${Math.max(1, Math.round((interview.finishedAt - interview.startedAt) / 60000))} of ${interview.minutes} minutes.`),
    interview.unreached > 0 && h('p', {}, `The interviewer had ${plural(interview.unreached, 'more change', 'more changes')} in mind. Try again to find out what.`),
    lessons.size > 0 && h('section', {}, h('h2', {}, 'Lessons to go over'),
      h('ul', {}, [...lessons].map(([slug, title]) => h('li', {}, h('a', { href: `/learn/${slug}` }, title))))),
    interview.rounds.map(part),
    h('p', {}, h('a', { href: '/mock' }, 'All mock interviews')));
  return { title: interview.title, el };
}
