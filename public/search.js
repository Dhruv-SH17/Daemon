import { api, h } from './util.js';

// The search box, opened from any page with the button at the top or Ctrl+K.
export function setUpSearch(navigate) {
  let results = [], chosen = 0, latest = 0, shown = '', timer; // `shown` is what the results are for
  const input = h('input', { type: 'search', placeholder: 'Lessons, drills, problems, interviews and your notes', role: 'combobox', 'aria-label': 'Search the site',
    'aria-expanded': 'false', 'aria-controls': 'search-results', 'aria-autocomplete': 'list', autocomplete: 'off', spellcheck: 'false', maxlength: 200 });
  const list = h('ul', { id: 'search-results', role: 'listbox', 'aria-label': 'Results' });
  const status = h('p', { class: 'muted', role: 'status' });
  const box = h('dialog', { class: 'search', 'aria-label': 'Search' }, input, status, list);
  document.body.append(box);

  const go = (r) => { box.close(); navigate(r.href); };
  function choose(i) {
    if (!results.length) return;
    chosen = (i + results.length) % results.length;
    [...list.children].forEach((li, n) => li.setAttribute('aria-selected', String(n === chosen)));
    input.setAttribute('aria-activedescendant', `result-${chosen}`);
    list.children[chosen].scrollIntoView({ block: 'nearest' });
  }
  function draw(message = '') {
    status.textContent = message;
    list.replaceChildren(...results.map((r, i) => h('li', { id: `result-${i}`, role: 'option', 'aria-selected': 'false', onclick: () => go(r), onpointermove: () => { if (i !== chosen) choose(i); } },
      h('span', { class: 'label' }, r.type), h('div', {}, h('strong', {}, r.title), r.heading && h('span', { class: 'muted' }, ` › ${r.heading}`), r.detail && h('p', { class: 'muted' }, r.detail)))));
    input.setAttribute('aria-expanded', String(results.length > 0));
    if (results.length) choose(0); else input.removeAttribute('aria-activedescendant');
  }
  async function find() {
    clearTimeout(timer);
    const n = ++latest, q = input.value.trim();
    let message = '';
    let found = [];
    if (q) {
      try {
        ({ results: found } = await api('POST', '/api/search', { q }));
        if (!found.length) message = 'Nothing has all of those words.';
      } catch (e) {
        message = e.message;
      }
    }
    if (n !== latest) return; // a newer search has started
    results = found;
    shown = q;
    draw(message);
  }
  function open() {
    if (document.querySelector('dialog[open]')) return;
    box.showModal();
    input.select();
    if (input.value) find(); // what it finds may have changed
  }

  input.addEventListener('input', () => { clearTimeout(timer); timer = setTimeout(find, 120); });
  input.addEventListener('keydown', async (e) => {
    if (e.isComposing) return;
    if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); choose(chosen + (e.key === 'ArrowDown' ? 1 : -1)); }
    if (e.key === 'Escape') { e.preventDefault(); box.close(); } // the first press would only clear the box
    if (e.key === 'Enter') {
      e.preventDefault();
      if (shown !== input.value.trim()) await find(); // it was pressed before the results came
      if (box.open && results[chosen]) go(results[chosen]);
    }
  });
  box.addEventListener('click', (e) => { if (e.target === box) box.close(); }); // outside it
  document.getElementById('search').addEventListener('click', open);
  addEventListener('keydown', (e) => {
    if (!(e.ctrlKey || e.metaKey) || e.shiftKey || e.altKey || e.key.toLowerCase() !== 'k') return;
    e.preventDefault();
    e.stopPropagation();
    if (box.open) box.close(); else open();
  }, { capture: true });
}
