import { codeBlock, h, plural } from './util.js';

const TEST_STATUS = {
  pass: 'Passed', wrong: 'Wrong answer', race: 'Data race', leak: 'Memory leak', memory: 'Memory error',
  ub: 'Undefined behaviour', timeout: 'Timed out', exception: 'Exception', crash: 'Crashed', skipped: 'Skipped',
};
const TEST_KIND = { sample: 'Sample', test: 'Hidden', thread: 'Threads', perf: 'Speed' };
const isSolution = (file) => file === 'solution.hpp' || file === 'solution.py';
export const RESULT_STATUS = { accepted: 'Accepted', failed: 'Failed', rejected: 'Rejected', compile_error: 'Compile error' };

const pre = (text) => h('pre', { class: 'output', tabindex: 0 }, text);
const formatMs = (ms) => (ms >= 1000 ? `${(ms / 1000).toFixed(2)} s` : `${Math.round(ms)} ms`);
const formatValue = (v) => v.toLocaleString('en-GB', { maximumSignificantDigits: 4 });

// Pulls the errors or warnings out of g++'s output. Ones in the user's code link to the line.
function diagnostics(text, kind, jump) {
  const all = [...text.matchAll(new RegExp(`^(\\S+?):(\\d+):(\\d+): (?:fatal )?${kind}: (.*)$`, 'gm'))];
  const found = [...new Map(all.map((m) => [`${m[1]}:${m[2]}:${m[4]}`, m])).values()]; // g++ often repeats itself
  if (!found.length) return null;
  return h('ul', { class: 'diagnostics' }, found.map(([, file, line, col, message]) => h('li', {},
    isSolution(file) && jump
      ? h('button', { type: 'button', class: 'link', onclick: () => jump(Number(line), Number(col)) }, `Line ${line}`)
      : h('span', {}, isSolution(file) ? `Line ${line}` : `${file}, line ${line}`),
    ' ', h('code', {}, message))));
}

function testItem(t) {
  const failed = t.status !== 'pass' && t.status !== 'skipped';
  const failedLine = Number(t.message.match(/\(tests\.(?:cpp|py):(\d+)\)$/)?.[1]);
  const metrics = t.metrics.map((m) => `${m.name}: ${formatValue(m.value)} ${m.unit}`).join(', ');
  const sanitizer = ['race', 'leak', 'memory', 'ub'].includes(t.status);
  return h('li', { class: `test ${failed ? 'fail' : t.status}` },
    h('div', { class: 'test-head' },
      h('span', { class: 'verdict' }, TEST_STATUS[t.status] ?? t.status),
      h('span', { class: 'test-name' }, t.name),
      h('span', { class: 'muted' }, TEST_KIND[t.kind] ?? t.kind, t.status !== 'skipped' && `, ${formatMs(t.ms)}`)),
    metrics && h('p', { class: 'metrics' }, metrics),
    t.message && h('p', { class: failed ? 'message' : 'muted' }, t.message),
    t.stdout && h('details', { open: failed }, h('summary', {}, 'Your output'), pre(t.stdout)),
    t.source && h('details', {}, h('summary', {}, 'Test code'), codeBlock(t.source.code, { language: t.source.code.startsWith('@') ? 'python' : 'cpp', firstLine: t.source.line, markLine: failedLine })),
    t.stderr.trim() && h('details', {}, h('summary', {}, sanitizer ? 'Sanitizer report' : 'Error output'), pre(t.stderr)));
}

// `jump(line, column)` moves the editor's cursor. Leave it out when showing an old submission.
export function resultView(r, { mode = 'submit', jump } = {}) {
  const passed = r.tests.filter((t) => t.status === 'pass').length;
  const good = r.status === 'accepted';
  const heading = (text) => h('h2', { class: `result-title ${good ? 'good' : 'bad'}` }, text);
  const parts = [r.saveError && h('p', { class: 'message' }, r.saveError)];

  if (r.status === 'judge_error') {
    parts.push(heading("The judge couldn't run"),
      h('p', {}, "Your code wasn't tested. This is usually a problem with the setup, not with your code."),
      pre(r.message),
      h('p', {}, 'Check that these work in a terminal, then try again:'),
      pre('wsl -d Ubuntu -- g++ --version\nwsl -d Ubuntu -- python3 --version'),
      h('p', { class: 'muted' }, 'README.md has more under Troubleshooting.'));
  } else if (r.status === 'compile_error') {
    parts.push(heading(r.language === 'python' ? "Your code couldn't start" : 'Compile error'), diagnostics(r.compiler, 'error', jump),
      h('details', { open: true }, h('summary', {}, r.language === 'python' ? 'Full output' : 'Full compiler output'), pre(r.compiler)));
  } else if (r.status === 'rejected') {
    parts.push(heading('Rejected'),
      h('p', {}, "Your code wasn't run, because it uses something this problem doesn't allow:"),
      h('ul', {}, r.messages.map((m) => h('li', {}, m))));
  } else {
    const run = mode === 'run';
    parts.push(
      heading(good ? (run ? 'Sample tests passed' : 'Accepted') : `${passed} of ${plural(r.tests.length, run ? 'sample test' : 'test')} passed`),
      good && run && h('p', { class: 'muted' }, 'Submit runs the hidden tests too.'));
    if (r.warnings?.trim()) {
      const count = (r.warnings.match(/: warning: /g) ?? []).length;
      parts.push(h('details', { class: 'warnings' }, h('summary', {}, count ? plural(count, 'compiler warning') : 'Compiler warnings'),
        diagnostics(r.warnings, 'warning', jump), pre(r.warnings)));
    }
    const rank = (t) => ({ pass: 1, skipped: 2 }[t.status] ?? 0); // failures first
    parts.push(h('ul', { class: 'tests' }, [...r.tests].sort((a, b) => rank(a) - rank(b)).map(testItem)));
  }
  return h('div', { class: 'result' }, parts);
}
