import { itemList } from './learn.js';
import { api, h, issueList } from './util.js';

export async function projectHome() {
  const { stages, issues } = await api('GET', '/api/project');
  const done = stages.filter((s) => s.status === 'solved').length;
  const next = stages.find((s) => s.status !== 'solved');
  const el = h('div', { class: 'page' },
    h('h1', {}, 'Project: a trading system'),
    h('p', {}, 'Build one system in stages, from raw market data packets to orders. Each stage is compiled with the code you wrote for the ones before it, so your own design has to hold up. ',
      'You can do them in any order: the reference code stands in for a stage you haven\'t solved.'),
    stages.length > 0 && h('p', {}, `${done} of ${stages.length} stages solved.`),
    next && h('p', {}, h('a', { class: 'button primary', href: `/project/${next.slug}` }, `${next.status === 'attempted' ? 'Continue' : 'Start'}: ${next.title}`)),
    itemList('project', stages),
    h('section', {},
      h('h2', {}, 'Take it with you'),
      h('p', {}, 'This writes the whole system to a new folder, with CMake, your tests and a program that trades and measures latency:'),
      h('pre', {}, h('code', {}, 'npm run export-project -- ../trading-system')),
      h('p', { class: 'muted' }, 'It uses your latest accepted code. Stages you haven\'t solved are filled in with the reference code, and the README says which.')),
    issueList(issues));
  return { title: 'Project', el };
}
