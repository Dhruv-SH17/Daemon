import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';

const at = (f) => new URL(`../public/${f}`, import.meta.url);
const listed = [...fs.readFileSync(at('firms.js'), 'utf8').matchAll(/\['([\w-]+)', ([\d.]+)\]/g)].map((m) => [m[1], Number(m[2])]);

test('every firm on the Roadmap has a logo in its own shape, with nothing in it but shapes', () => {
  assert.ok(listed.length > 15);
  assert.deepEqual(fs.readdirSync(at('firms')).sort(), listed.map(([name]) => `${name}.svg`).sort());
  for (const [name, ratio] of listed) {
    const svg = fs.readFileSync(at(`firms/${name}.svg`), 'utf8');
    const [, , w, h] = svg.match(/^<svg [^>]*viewBox="([^"]+)"/)[1].split(' ').map(Number);
    assert.ok(Math.abs(w / h / ratio - 1) < 0.01, `${name} is ${(w / h).toFixed(2)}, not ${ratio}`);
    assert.doesNotMatch(svg, /<script|<foreignObject|<image|\son\w+=|(?:href|src)="(?!#)|url\(["']?(?!#)/i, name);
  }
});
