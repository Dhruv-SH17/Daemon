import { api, h } from './util.js';
import { learnHome, lessonPage } from './learn.js';
import { dashboard } from './dashboard.js';
import { debuggingHome } from './debugging.js';
import { interviewPage } from './interview.js';
import { mockHome, mockPage } from './mock.js';
import { problemList } from './problems.js';
import { problemPage } from './problem.js';
import { puzzleHome, puzzlePage } from './puzzles.js';
import { projectHome } from './project.js';
import { reviewPage } from './review.js';
import { setUpSearch } from './search.js';
import { realInterviewsPage } from './real-interviews.js';
import { storiesPage } from './stories.js';
import { practise, questionHome, wrongAnswers } from './questions.js';

const PAGES = [
  [/^\/$/, dashboard],
  [/^\/roadmap$/, learnHome],
  [/^\/learn$/, learnHome], // its old address
  [/^\/learn\/([^/]+)$/, lessonPage],
  [/^\/drills\/([^/]+)$/, (page) => problemPage({ ...page, kind: 'drills' })],
  [/^\/problems$/, problemList],
  [/^\/problems\/([^/]+)$/, problemPage],
  [/^\/puzzles$/, puzzleHome],
  [/^\/puzzles\/(\d+)$/, puzzlePage],
  [/^\/debugging$/, debuggingHome],
  [/^\/debugging\/([^/]+)$/, (page) => problemPage({ ...page, kind: 'debugging' })],
  [/^\/project$/, projectHome],
  [/^\/project\/([^/]+)$/, (page) => problemPage({ ...page, kind: 'project' })],
  [/^\/questions$/, questionHome],
  [/^\/questions\/practise$/, practise],
  [/^\/wrong$/, wrongAnswers],
  [/^\/review$/, reviewPage],
  [/^\/mock$/, mockHome],
  [/^\/mock\/stories$/, storiesPage],
  [/^\/mock\/(\d+)$/, mockPage],
  [/^\/mock\/changing\/(\d+)$/, interviewPage],
  [/^\/interviews$/, realInterviewsPage],
];
const main = document.getElementById('main');
let current = new AbortController();

// Each page is an async function that gets { params, query, signal, navigate } and returns { title, el, wide }.
// The signal aborts when the user leaves the page. Pages use it to remove listeners and save work.
async function show({ scroll = 0, focus = true } = {}) {
  current.abort();
  const { signal } = current = new AbortController();
  const path = location.pathname;
  for (const a of document.querySelectorAll('[data-section]')) {
    if (a.dataset.section.split(' ').some((s) => path === s || path.startsWith(`${s}/`))) a.setAttribute('aria-current', 'page');
    else a.removeAttribute('aria-current');
  }
  const slow = setTimeout(() => { if (!signal.aborted) main.replaceChildren(h('p', { class: 'page muted' }, 'Loading…')); }, 200);
  let page;
  try {
    const [pattern, render] = PAGES.find(([p]) => p.test(path)) ?? [];
    if (!render) throw new Error("There's no page at this address.");
    page = await render({ params: path.match(pattern).slice(1), query: new URLSearchParams(location.search), signal, navigate });
  } catch (e) {
    if (!signal.aborted) console.error(e);
    page = {
      title: 'Error',
      el: h('div', { class: 'page' }, h('h1', {}, "This page couldn't be loaded"), h('p', {}, e.message),
        h('button', { type: 'button', onclick: () => show() }, 'Try again')),
    };
  }
  clearTimeout(slow);
  if (signal.aborted) return;
  document.title = path === '/' ? 'Daemon' : `${page.title} · Daemon`;
  document.body.classList.toggle('wide', Boolean(page.wide));
  main.replaceChildren(page.el);
  scrollTo(0, scroll);
  if (focus) main.focus({ preventScroll: true });
  showNotice();
}

function navigate(url) {
  history.replaceState({ scroll: scrollY }, '');
  history.pushState({}, '', url);
  show();
}

document.addEventListener('click', (e) => {
  const a = e.target.closest('a[href]');
  if (!a || e.defaultPrevented || e.button || e.ctrlKey || e.metaKey || e.shiftKey || e.altKey || a.target) return;
  if (a.getAttribute('href').startsWith('#') || a.origin !== location.origin) return;
  e.preventDefault();
  navigate(a.href);
});
document.querySelector('.skip').addEventListener('click', (e) => { e.preventDefault(); main.focus(); });
addEventListener('popstate', (e) => show({ scroll: e.state?.scroll ?? 0 }));

async function showNotice() {
  const box = document.getElementById('notice');
  const { notice } = await api('GET', '/api/progress').catch(() => ({}));
  box.replaceChildren(...(notice ? [h('p', {}, notice), h('button', {
    type: 'button',
    onclick: async () => { await api('POST', '/api/progress/dismiss-notice', {}).catch(() => {}); box.replaceChildren(); },
  }, 'Dismiss')] : []));
}

setUpSearch(navigate);

// The default theme follows the system. style.css has the colours of the others.
const themeMenu = document.getElementById('theme');
themeMenu.value = document.documentElement.dataset.theme ?? '';
if (themeMenu.selectedIndex < 0) themeMenu.value = ''; // a saved theme that no longer exists
themeMenu.addEventListener('change', () => {
  if (themeMenu.value) {
    document.documentElement.dataset.theme = themeMenu.value;
    localStorage.setItem('theme', themeMenu.value);
  } else {
    delete document.documentElement.dataset.theme;
    localStorage.removeItem('theme');
  }
});

history.scrollRestoration = 'manual';
show({ focus: false });
