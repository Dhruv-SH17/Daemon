import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';

const read = (f) => fs.readFileSync(new URL(`../public/${f}`, import.meta.url), 'utf8');
const css = read('style.css');
const names = (block) => [...block.matchAll(/--([\w-]+):/g)].map((m) => m[1]);
const themes = new Map([...css.matchAll(/:root\[data-theme="([\w-]+)"\] \{([^}]*--bg[^}]*)\}/g)].map(([, name, block]) => [name, block]));

const light = (hex) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16) / 255)
  .map((c) => (c <= 0.04045 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4)).reduce((sum, c, i) => sum + c * [0.2126, 0.7152, 0.0722][i], 0);
const contrast = (a, b) => { const [x, y] = [light(a), light(b)].sort((p, q) => q - p); return (x + 0.05) / (y + 0.05); };

test('the menu lists every theme', () => {
  const options = [...read('index.html').matchAll(/<option value="([\w-]*)"/g)].map((m) => m[1]);
  assert.deepEqual(options, ['', 'light', 'dark', ...themes.keys()]);
});

test('every theme sets every colour, and its text is easy to read', () => {
  assert.equal(themes.size, 5);
  const needed = names(css.match(/:root \{([^}]*)\}/)[1]).filter((n) => !['sans', 'mono'].includes(n));
  const bad = [];
  for (const [theme, block] of themes) {
    const v = Object.fromEntries([...block.matchAll(/--([\w-]+): (#[0-9a-f]{6});/g)].map((m) => [m[1], m[2]]));
    for (const n of [...needed, 'syn-bool', 'syn-function', 'syn-operator']) if (!v[n]) bad.push(`${theme} has no ${n}`);
    const check = (a, b, least) => { const c = contrast(v[a], v[b]); if (c < least) bad.push(`${theme}: ${a} on ${b} is ${c.toFixed(2)}, below ${least}`); };
    for (const back of ['bg', 'surface', 'sunken']) {
      for (const n of ['text', 'muted', 'accent', 'good', 'bad', 'warn', ...Object.keys(v).filter((k) => k.startsWith('syn-'))]) check(n, back, 4.5);
    }
    check('accent-text', 'accent', 4.5);
    check('bg', 'bad', 4.5); // the danger button
    check('control', 'surface', 3);
    check('text', 'selection', 4.5);
  }
  assert.deepEqual(bad, []);
});
