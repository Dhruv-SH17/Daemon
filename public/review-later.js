// Choosing how many days to wait before a coding problem comes back under Review.
import { api, h } from './util.js';

const DAYS = 7;
const KIND_LABELS = { problems: 'problem', drills: 'drill', debugging: 'debugging', project: 'project' };

export const inDays = (due) => {
  const today = new Date().setHours(0, 0, 0, 0);
  const n = Math.round((due - today) / 86_400_000);
  return n <= 0 ? 'today' : n === 1 ? 'tomorrow' : `in ${n} days`;
};

const daysInput = (value = DAYS) => h('input', { type: 'number', min: 1, max: 365, step: 1, required: true, value });

// Sets, changes or removes the timer on `item`. Resolves to the saved timer, null if it was removed, or undefined if nothing changed.
export function timerDialog({ title, timer, item }) {
  return new Promise((resolve) => {
    let result;
    const days = daysInput(timer?.days);
    const problem = h('p', { class: 'bad', role: 'alert' });
    const send = async (request) => {
      try {
        result = await request();
        dialog.close();
      } catch (e) {
        problem.textContent = `Not saved. ${e.message}`;
      }
    };
    const save = () => send(() => (timer
      ? api('PUT', `/api/review/custom/${timer.id}`, { days: Number(days.value) })
      : api('POST', '/api/review/custom', { kind: item.kind, slug: item.slug, days: Number(days.value) })));
    const remove = () => send(async () => { await api('DELETE', `/api/review/custom/${timer.id}`, {}); return null; });
    const dialog = h('dialog', { class: 'timer-dialog', 'aria-labelledby': 'dialog-title' },
      h('form', { onsubmit: (e) => { e.preventDefault(); save(); } },
        h('h2', { id: 'dialog-title' }, 'Review later'),
        h('p', {}, `${title} ${timer ? `comes back ${inDays(timer.due)}. To change that, count the days from today.` : 'will come back under Review, to solve again from scratch.'}`),
        h('label', { class: 'field' }, h('span', {}, 'Days from today'), days),
        problem,
        h('div', { class: 'row end' },
          timer && h('button', { type: 'button', class: 'quiet', onclick: remove }, 'Remove timer'),
          h('button', { type: 'button', onclick: () => dialog.close() }, 'Cancel'),
          h('button', { type: 'submit', class: 'primary' }, 'Save'))));
    dialog.addEventListener('close', () => { dialog.remove(); resolve(result); });
    document.body.append(dialog);
    dialog.showModal();
    days.select();
  });
}

// A form to add an exercise from the site, or a problem from somewhere else. Calls `added` with the saved timer.
export function addForm(added) {
  const choices = new Map();
  const options = h('datalist', { id: 'review-choices' });
  const name = h('input', { type: 'text', required: true, maxlength: 200, list: 'review-choices', autocomplete: 'off', oninput: match });
  const url = h('input', { type: 'url', maxlength: 2000, placeholder: 'https://' });
  const link = h('label', { class: 'field grow' }, h('span', {}, 'Link (optional)'), url);
  const days = daysInput();
  const problem = h('p', { class: 'bad', role: 'alert' });
  const chosen = () => choices.get(name.value.trim().toLowerCase());
  function match() { link.hidden = Boolean(chosen()); } // the site knows where its own exercises are

  api('GET', '/api/review/choices').then(({ choices: list }) => {
    for (const c of list) {
      const label = `${c.title} (${KIND_LABELS[c.kind]})`;
      choices.set(label.toLowerCase(), c);
      options.append(h('option', { value: label }));
    }
    match();
  }, (e) => { problem.textContent = `The site's exercises couldn't be listed. ${e.message}`; });

  return h('form', { 'aria-label': 'Add a coding problem', onsubmit: async (e) => {
    e.preventDefault();
    problem.textContent = '';
    const site = chosen();
    try {
      added(await api('POST', '/api/review/custom', { days: Number(days.value), ...(site ? { kind: site.kind, slug: site.slug } : { title: name.value, url: url.value }) }));
    } catch (err) {
      problem.textContent = `Not added. ${err.message}`;
    }
  } },
  h('div', { class: 'plan-form' },
    h('label', { class: 'field grow' }, h('span', {}, 'Problem on this site, or any name'), name), options, link,
    h('label', { class: 'field' }, h('span', {}, 'Days to wait'), days),
    h('button', { type: 'submit', class: 'primary' }, 'Add')),
  problem);
}
