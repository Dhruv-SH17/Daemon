import { cppLanguage } from '@codemirror/lang-cpp';
import { pythonLanguage } from '@codemirror/lang-python';
import { SQLite } from '@codemirror/lang-sql';
import { highlightCode } from '@lezer/highlight';
import { highlighters } from './highlight.js';
import DOMPurify from 'dompurify';
import { Marked } from 'marked';

// Builds an element. Children are added as text or nodes, never parsed as HTML.
export function h(tag, props = {}, ...children) {
  const el = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) {
    if (v === undefined || v === null || v === false) continue;
    if (k.startsWith('on')) el.addEventListener(k.slice(2), v);
    else if (k === 'class') el.className = v;
    else if (k === 'value') el.value = v;
    else el.setAttribute(k, v === true ? '' : v);
  }
  el.append(...children.flat(Infinity).filter((c) => c !== null && c !== undefined && c !== false));
  return el;
}

// ---------- Server ----------

export class ApiError extends Error {
  constructor(status, body) { super(body.error || `The server returned ${status}`); this.status = status; this.body = body; }
}

export async function api(method, url, body, options = {}) {
  let res, data;
  try {
    res = await fetch(url, {
      method, ...options,
      ...(body !== undefined && { body: JSON.stringify(body), headers: { 'Content-Type': 'application/json' } }),
    });
    data = await res.json();
  } catch {
    throw new ApiError(0, { error: "Can't reach the server. Check that it's still running, or start it with npm start." });
  }
  if (!res.ok) throw new ApiError(res.status, data);
  return data;
}

// ---------- Markdown and code ----------

const PARSERS = { cpp: cppLanguage.parser, python: pythonLanguage.parser, sql: SQLite.language.parser };
const LANGUAGES = { ...Object.fromEntries(['cpp', 'c++', 'c', 'cc', 'hpp', 'h', 'cxx'].map((l) => [l, 'cpp'])), py: 'python', python: 'python', sql: 'sql' };

// Returns one <span class="line"> per line of code. It's only highlighted if `language` is a key of PARSERS.
function highlightLines(code, language) {
  const lines = [h('span', { class: 'line' })];
  const put = (text, cls) => lines.at(-1).append(cls ? h('span', { class: cls }, text) : text);
  const lineBreak = () => { lines.at(-1).append('\n'); lines.push(h('span', { class: 'line' })); };
  if (Object.hasOwn(PARSERS, language ?? '')) highlightCode(code, PARSERS[language].parse(code), highlighters, put, lineBreak);
  else code.split('\n').forEach((l, i) => { if (i) lineBreak(); put(l); });
  return lines;
}

export function codeBlock(code, { language = 'cpp', firstLine, markLine } = {}) {
  const lines = highlightLines(code.replace(/\n+$/, ''), language);
  if (firstLine) {
    lines.forEach((l, i) => {
      l.dataset.n = firstLine + i;
      if (firstLine + i === markLine) l.classList.add('marked');
    });
  }
  return h('pre', { class: firstLine ? 'code numbered' : 'code', tabindex: 0 }, h('code', {}, lines));
}

const escapeHtml = (s) => s.replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);
const marked = new Marked({
  renderer: {
    // Content is Markdown only. Anything that looks like a tag is more likely to be vector<int>.
    html: ({ text }) => (/^<(br|\/?su[bp])\s*\/?>$/i.test(text.trim()) ? text : escapeHtml(text)),
    code({ text, lang }) {
      return codeBlock(text, { language: LANGUAGES[(lang || '').toLowerCase().split(/\s/)[0]] ?? null }).outerHTML;
    },
  },
});

export function markdown(text, cls = 'prose') {
  const fragment = DOMPurify.sanitize(marked.parse(text), {
    RETURN_DOM_FRAGMENT: true, FORBID_TAGS: ['style', 'form', 'input', 'button'], FORBID_ATTR: ['style', 'id'],
  });
  for (const a of fragment.querySelectorAll('a[href]:not([href^="/"])')) { a.target = '_blank'; a.rel = 'noopener noreferrer'; }
  for (const table of fragment.querySelectorAll('table')) {
    const wrap = h('div', { class: 'table-wrap', tabindex: 0 });
    table.replaceWith(wrap);
    wrap.append(table);
  }
  return h('div', { class: cls }, fragment);
}

// ---------- Small helpers ----------

const TOPIC_NAMES = { cpu: 'CPU', os: 'Operating systems', sql: 'SQL' };
export const topicName = (t) => TOPIC_NAMES[t] ?? t.charAt(0).toUpperCase() + t.slice(1).replaceAll('-', ' ');
export const byName = (a, b) => topicName(a).localeCompare(topicName(b));
export const DIFFICULTIES = ['easy', 'medium', 'hard'];
export const capital = (s) => s.charAt(0).toUpperCase() + s.slice(1);
export const plural = (n, one, many = `${one}s`) => `${n} ${n === 1 ? one : many}`;
export const formatDate = (ms) => new Date(ms).toLocaleString('en-GB', { day: 'numeric', month: 'short', year: 'numeric', hour: '2-digit', minute: '2-digit' });

// Shuffles in the same order each time for the same seed, so options don't move when a page reloads.
export function shuffled(items, seed) {
  let x = 2166136261;
  for (const c of seed) x = Math.imul(x ^ c.charCodeAt(0), 16777619);
  const random = () => { // mulberry32
    x = (x + 0x6D2B79F5) | 0;
    let t = Math.imul(x ^ (x >>> 15), 1 | x);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
  const a = [...items];
  for (let i = a.length - 1; i > 0; i--) {
    const j = Math.floor(random() * (i + 1));
    [a[i], a[j]] = [a[j], a[i]];
  }
  return a;
}

export function bar(done, total) {
  const fill = h('span', { class: 'bar-fill' });
  fill.style.width = `${total ? (100 * done) / total : 0}%`;
  return h('span', { class: 'bar', 'aria-hidden': 'true' }, fill);
}

export function select(label, value, options, onchange) {
  return h('label', { class: 'field' }, h('span', {}, label),
    h('select', { onchange: (e) => onchange(e.target.value) },
      options.map(([v, text]) => h('option', { value: v, selected: v === value }, text))));
}

export function issueList(issues) {
  if (!issues.length) return null;
  return h('details', { class: 'issues' },
    h('summary', {}, `${plural(issues.length, 'content item')} couldn't be loaded`),
    h('ul', {}, issues.map((i) => h('li', {}, h('code', {}, i)))));
}

let toastTimer;
export function toast(message) {
  const el = document.getElementById('toast');
  el.textContent = message;
  el.classList.add('show');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove('show'), 5000);
}

// Resolves to true if the user confirms.
export function confirmDialog({ title, text, action, danger = false }) {
  return new Promise((resolve) => {
    const dialog = h('dialog', { 'aria-labelledby': 'dialog-title' },
      h('h2', { id: 'dialog-title' }, title),
      h('p', {}, text),
      h('div', { class: 'row end' },
        h('button', { type: 'button', autofocus: true, onclick: () => dialog.close('') }, 'Cancel'),
        h('button', { type: 'button', class: danger ? 'danger' : 'primary', onclick: () => dialog.close('yes') }, action)));
    dialog.addEventListener('close', () => { dialog.remove(); resolve(dialog.returnValue === 'yes'); });
    document.body.append(dialog);
    dialog.showModal();
  });
}

// A draggable divider. It sets `variable` on `container` to the size of the first pane, as a percentage.
export function splitter({ container, vertical = false, variable, key, initial, label, min, max }) {
  let value;
  const el = h('div', {
    class: `splitter ${vertical ? 'vertical' : ''}`, role: 'separator', tabindex: 0, 'aria-label': label,
    'aria-orientation': vertical ? 'horizontal' : 'vertical', 'aria-valuemin': min, 'aria-valuemax': max,
  });
  const set = (v) => {
    value = Math.min(max, Math.max(min, v));
    container.style.setProperty(variable, `${value}%`);
    el.setAttribute('aria-valuenow', Math.round(value));
  };
  const save = () => localStorage.setItem(key, value);
  set(Number(localStorage.getItem(key)) || initial);
  el.addEventListener('pointerdown', (e) => {
    e.preventDefault();
    el.focus();
    el.setPointerCapture(e.pointerId);
    el.classList.add('dragging');
  });
  el.addEventListener('pointermove', (e) => {
    if (!el.hasPointerCapture(e.pointerId)) return;
    const box = container.getBoundingClientRect();
    set(vertical ? (100 * (e.clientY - box.top)) / box.height : (100 * (e.clientX - box.left)) / box.width);
  });
  el.addEventListener('lostpointercapture', () => { el.classList.remove('dragging'); save(); });
  el.addEventListener('dblclick', () => { set(initial); save(); });
  el.addEventListener('keydown', (e) => {
    const step = { ArrowLeft: -2, ArrowUp: -2, ArrowRight: 2, ArrowDown: 2 }[e.key];
    if (!step) return;
    e.preventDefault();
    set(value + step);
    save();
  });
  return el;
}

// Accessible tabs. `items` is [{ id, label, render }]. render returns a node each time its tab is opened.
export function tabs(items, label) {
  const panel = h('div', { class: 'tab-panel', role: 'tabpanel', id: 'tab-panel', tabindex: 0 });
  const buttons = new Map(items.map((t) => [t.id, h('button', {
    type: 'button', role: 'tab', id: `tab-${t.id}`, 'aria-controls': 'tab-panel', onclick: () => open(t.id),
  }, t.label)]));
  const list = h('div', { class: 'tabs', role: 'tablist', 'aria-label': label }, [...buttons.values()]);
  let current;
  function open(id) {
    current = id;
    for (const [k, b] of buttons) {
      b.setAttribute('aria-selected', k === id);
      b.tabIndex = k === id ? 0 : -1;
    }
    panel.setAttribute('aria-labelledby', `tab-${id}`);
    panel.replaceChildren(items.find((t) => t.id === id).render());
    panel.scrollTop = 0;
  }
  list.addEventListener('keydown', (e) => {
    const ids = [...buttons.keys()];
    const i = ids.indexOf(current);
    const next = { ArrowRight: (i + 1) % ids.length, ArrowLeft: (i - 1 + ids.length) % ids.length, Home: 0, End: ids.length - 1 }[e.key];
    if (next === undefined) return;
    e.preventDefault();
    open(ids[next]);
    buttons.get(ids[next]).focus();
  });
  open(items[0].id);
  return {
    list, panel, open,
    refresh: (id) => { if (current === id) open(id); },
    setLabel: (id, text) => { buttons.get(id).textContent = text; },
  };
}
