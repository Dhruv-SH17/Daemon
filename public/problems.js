import { api, byName, capital, DIFFICULTIES, h, issueList, plural, select, topicName } from './util.js';

const STATUSES = ['new', 'attempted', 'solved'];
const LANGUAGES = [['cpp', 'C++'], ['python', 'Python'], ['sql', 'SQL']];

export async function problemList({ query, signal }) {
  const { problems, issues } = await api('GET', '/api/problems');
  const topics = [...new Set(problems.flatMap((p) => p.topics))].sort(byName);
  const filter = { q: query.get('q') ?? '' };
  for (const [k, values] of Object.entries({ difficulty: DIFFICULTIES, topic: topics, status: STATUSES, language: LANGUAGES.map(([l]) => l) })) {
    filter[k] = values.includes(query.get(k)) ? query.get(k) : '';
  }

  const list = h('ol', { class: 'problem-list' });
  const count = h('p', { class: 'muted', role: 'status' });
  const search = h('input', { type: 'search', value: filter.q, oninput: (e) => { filter.q = e.target.value; update(); } });

  function update() {
    const params = new URLSearchParams(Object.entries(filter).filter(([, v]) => v));
    history.replaceState(history.state, '', params.size ? `/problems?${params}` : '/problems');
    const words = filter.q.toLowerCase().split(/\s+/).filter(Boolean);
    const shown = problems.filter((p) => {
      const text = `${p.title} ${p.summary} ${p.topics.map(topicName).join(' ')}`.toLowerCase();
      return (!filter.difficulty || p.difficulty === filter.difficulty) && (!filter.topic || p.topics.includes(filter.topic))
        && (!filter.status || p.status === filter.status) && (!filter.language || p.language === filter.language) && words.every((w) => text.includes(w));
    });
    count.textContent = shown.length === problems.length ? plural(problems.length, 'problem')
      : shown.length ? `${shown.length} of ${plural(problems.length, 'problem')}` : 'No problems match these filters.';
    list.replaceChildren(...shown.map((p) => h('li', {},
      h('span', { class: `state state-${p.status}` }, capital(p.status)),
      h('div', { class: 'what' }, h('a', { href: `/problems/${p.slug}` }, p.title), h('p', {}, p.summary)),
      h('span', { class: 'topics-list' }, p.topics.map(topicName).join(', ')),
      h('span', {}, capital(p.difficulty)),
      h('span', { class: 'minutes' }, p.estimatedMinutes ? `${p.estimatedMinutes} min` : ''))));
  }
  const pick = (k) => (v) => { filter[k] = v; update(); };
  const el = h('div', { class: 'page' },
    h('h1', {}, 'Problems'),
    h('div', { class: 'filters' },
      h('label', { class: 'field grow' }, h('span', {}, 'Search'), search),
      select('Difficulty', filter.difficulty, [['', 'Any'], ...DIFFICULTIES.map((d) => [d, capital(d)])], pick('difficulty')),
      select('Topic', filter.topic, [['', 'Any'], ...topics.map((t) => [t, topicName(t)])], pick('topic')),
      select('Status', filter.status, [['', 'Any'], ...STATUSES.map((s) => [s, capital(s)])], pick('status')),
      select('Language', filter.language, [['', 'Any'], ...LANGUAGES], pick('language'))),
    count, list, issueList(issues));
  document.addEventListener('keydown', (e) => {
    if (e.key === '/' && !e.target.closest('input, select, textarea')) { e.preventDefault(); search.focus(); }
  }, { signal });
  update();
  return { title: 'Problems', el };
}
