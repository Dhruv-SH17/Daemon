import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { asMap, stageFiles, stages } from './project.js';

const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'project-'));
test.after(() => fs.rmSync(dir, { recursive: true }));
for (const name of ['types.hpp', 'exchange.hpp']) fs.writeFileSync(path.join(dir, name), `// ${name}\r\n`);
for (const [slug, order] of [['last', 3], ['first', 1], ['middle', 2]]) {
  fs.mkdirSync(path.join(dir, slug));
  fs.writeFileSync(path.join(dir, slug, 'meta.json'), JSON.stringify({ title: slug, file: `${slug}.hpp`, order }));
  fs.writeFileSync(path.join(dir, slug, 'solution.hpp'), `// reference ${slug}`);
}

test('stages are in order, whatever their folders are called', () => {
  assert.deepEqual(stages(dir).map((s) => s.slug), ['first', 'middle', 'last']);
});

test('the first stage only gets the shared headers', () => {
  assert.deepEqual(asMap(stageFiles(dir, 'first')), { 'types.hpp': '// types.hpp\n', 'exchange.hpp': '// exchange.hpp\n' });
});

test('a later stage gets your code where there is some, and never its own', () => {
  const files = stageFiles(dir, 'last', (slug) => (slug === 'middle' ? '// mine' : null)).slice(2);
  assert.deepEqual(files.map((f) => [f.name, f.from, f.code]), [['first.hpp', 'reference', '// reference first'], ['middle.hpp', 'yours', '// mine']]);
});
