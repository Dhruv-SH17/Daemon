import { api, h, plural, toast } from './util.js';

const OUTCOME = { solved: 'Solved by yourself', helped: 'Solved with help', unsolved: 'Not solved', not_reached: 'Not reached' };

function copyButton(id, full, label, primary) {
  const note = h('span', { class: 'muted', role: 'status' });
  const button = h('button', { type: 'button', class: primary ? 'primary' : '', onclick: async () => {
    try {
      const { prompt } = await api('POST', `/api/puzzles/${id}/prompt`, { full });
      await navigator.clipboard.writeText(prompt);
      note.textContent = 'Copied';
    } catch (e) {
      note.textContent = '';
      toast(`Not copied. ${e.message}`);
    }
  } }, label);
  return h('div', { class: 'row' }, button, note);
}

// How to have Claude give this puzzle as an interview.
export const claudePanel = (id, open) => h('details', { class: 'claude', open }, h('summary', {}, 'Interview with Claude'),
  h('ol', {},
    h('li', {}, 'Copy the prompt, paste it into a new chat in the Claude desktop app, and send it.', copyButton(id, false, 'Copy the prompt', true)),
    h('li', {}, "When Claude says it's ready, turn on voice mode and say hello. Ask it anything you'd ask an interviewer, instead of using the buttons for answers and hints here."),
    h('li', {}, "Write and submit your code here. Claude can read it as you type. When Claude changes the problem, press the button that moves you on."),
    h('li', {}, 'At the end, press End puzzle, and paste the results that Claude writes into the page that opens.')),
  h('details', {}, h('summary', {}, "If Claude can't reach the site"),
    h('p', {}, 'Claude reads the script and your code through a connection that you set up once, with ', h('code', {}, 'npm run connect-claude'), '. It only works in the desktop app, on this computer. If it asks whether it may use a tool, choose to always allow it.'),
    h('p', {}, "Elsewhere, such as on your phone, use the full prompt. It contains the solutions, so don't read it. You'll have to paste your code into the chat when Claude asks."),
    copyButton(id, true, 'Copy the full prompt')));

// On the report: where to paste Claude's results, or what they said.
export function claudeResults(interview, reload) {
  const box = h('textarea', { rows: 6, spellcheck: 'false' });
  const problem = h('p', { class: 'bad', role: 'alert' });
  const form = h('form', { onsubmit: async (e) => {
    e.preventDefault();
    problem.textContent = '';
    try {
      await api('POST', `/api/puzzles/${interview.id}/results`, { text: box.value });
      reload();
    } catch (err) {
      problem.textContent = err.message;
    }
  } }, h('label', { class: 'answer-box' }, h('span', {}, "Paste the results that Claude wrote"), box), problem, h('div', { class: 'row' }, h('button', { type: 'submit', class: 'primary' }, 'Read the results')));

  const r = interview.results;
  if (!r) return h('section', { class: 'part' }, h('h2', {}, 'Were you interviewed by Claude?'), h('p', { class: 'muted' }, interview.rule), form);
  const list = (title, items) => items.length > 0 && h('div', {}, h('h3', {}, title), h('ul', {}, items.map((t) => h('li', {}, t))));
  return h('section', { class: 'part' },
    h('h2', {}, 'Your interview with Claude: ', h('span', { class: r.passed ? 'good' : 'bad' }, r.passed ? 'Pass' : 'Fail')),
    r.reasons.length > 0 && h('ul', {}, r.reasons.map((t) => h('li', {}, t))),
    h('p', { class: 'muted' }, interview.rule),
    r.summary && h('p', {}, r.summary),
    h('h3', {}, `Scores: ${r.average.toFixed(1)} of 4 on average`),
    h('dl', { class: 'clarify' }, r.scores.map((s) => [h('dt', {}, `${s.title}: ${s.score} of 4`), h('dd', {}, s.why)])),
    h('div', { class: 'columns' }, list('What went well', r.strengths), list('What to do differently', r.improve)),
    list('Topics to go over', r.study),
    h('h3', {}, "Claude's notes on each part"),
    // Claude's view of each part. Whether the tests accepted it is under the part itself.
    h('ol', {}, r.parts.slice(0, interview.reached).map((p) => h('li', {}, `${OUTCOME[p.outcome]}${p.hints ? `, ${plural(p.hints, 'hint')}` : ''}. ${p.notes}`))),
    h('details', {}, h('summary', {}, 'Paste different results'), form));
}
