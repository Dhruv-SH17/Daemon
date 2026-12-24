// The project is one trading system, built in stages. Each stage is compiled with the files before it.
import fs from 'node:fs';
import path from 'node:path';

const read = (...p) => fs.readFileSync(path.join(...p), 'utf8').replaceAll('\r\n', '\n');
export const GIVEN = ['types.hpp', 'exchange.hpp'];

// Stages in order: { slug, title, file, order }. `file` is what later stages include it as.
export function stages(dir) {
  if (!fs.existsSync(dir)) return [];
  return fs.readdirSync(dir, { withFileTypes: true }).filter((e) => e.isDirectory() && fs.existsSync(path.join(dir, e.name, 'meta.json')))
    .map((e) => ({ slug: e.name, ...JSON.parse(read(dir, e.name, 'meta.json')) }))
    .sort((a, b) => a.order - b.order);
}

// Everything that a stage is compiled with: { name, code, from, slug?, title? }.
// `yours(slug)` returns the user's code for an earlier stage. The reference solution is used when there's none.
export function stageFiles(dir, slug, yours = () => null) {
  const all = stages(dir);
  const at = all.findIndex((s) => s.slug === slug);
  return [
    ...GIVEN.map((name) => ({ name, code: read(dir, name), from: 'given' })),
    ...all.slice(0, Math.max(at, 0)).map((s) => {
      const code = yours(s.slug);
      return { name: s.file, slug: s.slug, title: s.title, code: code ?? read(dir, s.slug, 'solution.hpp'), from: code === null ? 'reference' : 'yours' };
    }),
  ];
}
export const asMap = (files) => Object.fromEntries(files.map((f) => [f.name, f.code]));
