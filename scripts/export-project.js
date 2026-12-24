// Writes the finished trading system to a new folder as a project of its own, with CMake and tests.
// Usage: npm run export-project -- <folder>
// It uses the latest accepted code for each stage, and the reference code for stages that aren't solved.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { GIVEN, stages } from '../lib/project.js';

const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const PROJECT = path.join(ROOT, 'project');
const TEMPLATE = path.join(ROOT, 'templates', 'trading-system');
const DATA_DIR = path.resolve(process.env.DATA_DIR || path.join(ROOT, 'data'));

const stop = (message) => { console.error(message); process.exit(1); };
const [target, ...rest] = process.argv.slice(2);
if (!target || rest.length) stop('Usage: npm run export-project -- <folder>');
const out = path.resolve(process.env.INIT_CWD ?? '.', target);
if (fs.existsSync(out) && (!fs.statSync(out).isDirectory() || fs.readdirSync(out).length)) stop(`${out} already exists and isn't an empty folder. Choose another.`);

const read = (...p) => fs.readFileSync(path.join(...p), 'utf8').replaceAll('\r\n', '\n');
const write = (name, text) => {
  fs.mkdirSync(path.dirname(path.join(out, name)), { recursive: true });
  fs.writeFileSync(path.join(out, name), text);
};

// Only read, so that a damaged progress file is left for the site to deal with.
let progress = {};
const progressFile = path.join(DATA_DIR, 'progress.json');
if (fs.existsSync(progressFile)) {
  try {
    progress = JSON.parse(read(progressFile)).project ?? {};
  } catch (e) {
    stop(`${progressFile} couldn't be read: ${e.message}`);
  }
}

const parts = stages(PROJECT).map((s) => {
  const mine = progress[s.slug]?.submissions?.findLast((x) => x.status === 'accepted')?.code;
  return { ...s, yours: mine !== undefined, code: mine?.replaceAll('\r\n', '\n') ?? read(PROJECT, s.slug, 'solution.hpp') };
});
const unwritten = parts.filter((s) => !fs.existsSync(path.join(PROJECT, s.slug, 'tests.cpp')));
if (unwritten.length) stop(`These stages have no tests yet: ${unwritten.map((s) => s.slug).join(', ')}`);

for (const name of GIVEN) write(`include/${name}`, read(PROJECT, name));
for (const s of parts) {
  write(`include/${s.file}`, s.code.endsWith('\n') ? s.code : `${s.code}\n`);
  write(`tests/${s.slug}/solution.hpp`, `#pragma once\n#include "${s.file}"\n`); // the tests include the stage by this name
  write(`tests/${s.slug}/tests.cpp`, read(PROJECT, s.slug, 'tests.cpp'));
}
write('tests/harness.hpp', read(ROOT, 'judge', 'harness.hpp'));
for (const name of ['CMakeLists.txt', '.gitignore', 'src/replay.cpp', 'tests/run.sh']) write(name, read(TEMPLATE, name));

const table = parts.map((s) => `| \`include/${s.file}\` | ${s.summary} | ${s.yours ? 'My code' : 'Reference code'} |`).join('\n');
write('README.md', read(TEMPLATE, 'README.md').replace('<!--parts-->', () => table));

console.log(`Written to ${out}`);
for (const s of parts) console.log(`  ${s.file.padEnd(20)} ${s.yours ? 'your code' : 'reference code (stage not solved yet)'}`);
console.log('Its README.md explains how to build it. To make it a repository, run "git init" there.');
