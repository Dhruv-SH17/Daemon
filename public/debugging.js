import { itemList } from './learn.js';
import { api, codeBlock, h, issueList, markdown, plural, toast } from './util.js';

export async function debuggingHome() {
  const { exercises, issues } = await api('GET', '/api/debugging');
  const el = h('div', { class: 'page' },
    h('h1', {}, 'Debugging and code review'),
    h('p', {}, "Each exercise is a few hundred lines that somebody else wrote. Something is wrong: it's slow, it has a race, or its design leads to bugs. "),
    h('ol', {},
      h('li', {}, 'Read the code first, under Code review, and note what you find. Then compare your notes with the answer.'),
      h('li', {}, 'Fix the code in the editor, and submit it. The tests check that it does its job, and that the problems have gone.')),
    exercises.length ? itemList('debugging', exercises) : h('p', { class: 'muted' }, 'There are no exercises yet.'),
    issueList(issues));
  return { title: 'Debugging', el };
}

const KIND = { bug: 'Bug', race: 'Race', slow: 'Slow', design: 'Design' };
const ranges = (lines) => lines.map(([a, b]) => (a === b ? `line ${a}` : `lines ${a} to ${b}`)).join(', ');

// The original code, which doesn't change as the user edits their own copy, with their notes on its lines.
export function notesTab(problem, base) {
  const box = h('div', {});
  let { list, findings } = problem.notes;
  let timer, pending = Promise.resolve();

  // Saves in order, so an older set of notes never replaces a newer one.
  function save(compare = false) {
    clearTimeout(timer);
    problem.notes = { list, findings: null };
    const notes = list.map(({ line, text }) => ({ line, text }));
    const saved = pending.then(() => api('PUT', `${base}/notes`, { notes, compare }));
    pending = saved.catch((e) => toast(`Your notes couldn't be saved. ${e.message}`));
    return saved;
  }

  function add(line) {
    if (findings) return;
    if (!list.some((n) => n.line === line)) {
      list = [...list, { line, text: '' }].sort((a, b) => a.line - b.line);
      save().catch(() => {});
      draw();
    }
    box.querySelector(`[data-note="${line}"]`).focus();
  }

  async function compare() {
    try {
      ({ list, findings } = problem.notes = await save(true));
      draw();
      box.querySelector('h2').focus();
    } catch { /* save has said why */ }
  }

  const noteList = () => h('ul', { class: 'notes' }, list.map((n) => h('li', {},
    h('button', { type: 'button', class: 'link', onclick: () => box.querySelector(`.line[data-n="${n.line}"]`).scrollIntoView({ block: 'center' }) }, `Line ${n.line}`),
    findings
      ? [h('p', {}, n.text || '(no text)'), h('span', { class: n.matched ? 'good' : 'muted' }, n.matched ? 'At a finding' : 'Not a finding')]
      : [h('textarea', { rows: 2, 'data-note': n.line, 'aria-label': `Note on line ${n.line}`, maxlength: 2000, oninput: (e) => {
        n.text = e.target.value;
        clearTimeout(timer);
        timer = setTimeout(() => save().catch(() => {}), 800);
      }, onblur: () => save().catch(() => {}) }, n.text),
      h('button', { type: 'button', class: 'quiet', onclick: () => { list = list.filter((x) => x !== n); save().catch(() => {}); draw(); } }, 'Remove')])));

  function answer() {
    const found = findings.filter((f) => f.found).length;
    return [h('p', {}, `You marked ${found} of ${plural(findings.length, 'finding')}. This only compares line numbers, so check your reasons against these. If you noted something that isn't listed, it may still be a fair point.`),
      h('ol', { class: 'findings' }, findings.map((f) => h('li', {},
        h('h3', {}, f.title),
        h('p', { class: 'facts' }, h('span', { class: f.found ? 'good' : 'bad' }, f.found ? 'Found' : 'Missed'), h('span', {}, KIND[f.kind]), h('span', {}, ranges(f.lines))),
        markdown(f.why))))];
  }

  function draw() {
    const code = codeBlock(problem.starter, { language: problem.language, firstLine: 1 });
    const noted = new Set(list.map((n) => n.line));
    const lines = [...code.querySelectorAll('.line')];
    lines.forEach((l, i) => l.classList.toggle('marked', findings ? findings.some((f) => f.lines.some(([a, b]) => i + 1 >= a && i + 1 <= b)) : noted.has(i + 1)));
    if (!findings) {
      code.classList.add('pick-lines');
      code.addEventListener('click', (e) => {
        const line = e.target.closest('.line');
        if (line && !String(getSelection())) add(Number(line.dataset.n));
      });
    }
    const number = h('input', { type: 'number', min: 1, max: lines.length, required: true });
    box.replaceChildren(...[
      h('h2', { tabindex: -1 }, findings ? 'What was wrong' : 'Read the code'),
      ...(findings ? answer() : [
        h('p', {}, 'This is the code as you were given it. Select a line to note what\'s wrong there and why, as you would in a review. Compare when you think you\'ve found everything.'),
        h('form', { class: 'row', onsubmit: (e) => { e.preventDefault(); add(Number(number.value)); } },
          h('label', { class: 'row' }, 'Line', number), h('button', { type: 'submit' }, 'Add a note'))]),
      list.length > 0 && h('h2', {}, 'Your notes'), list.length > 0 && noteList(),
      findings
        ? h('button', { type: 'button', onclick: () => { findings = null; list = list.map(({ line, text }) => ({ line, text })); save().catch(() => {}); draw(); } }, 'Hide the answer and edit my notes')
        : h('button', { type: 'button', class: 'primary', onclick: compare }, list.length ? 'Compare with the answer' : 'Show the answer without any notes'),
      h('h2', {}, 'The code'), code].filter(Boolean));
  }
  draw();
  return box;
}
