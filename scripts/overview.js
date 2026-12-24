// Writes a summary of the site and your progress as Markdown, for planning your study time with Claude or anyone else.
// Usage: npm run overview [-- <file>]   (overview.md by default)
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createContent } from '../lib/content.js';
import { overview } from '../lib/overview.js';

const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), '..');
const DATA_DIR = path.resolve(process.env.DATA_DIR || path.join(ROOT, 'data'));
const stop = (message) => { console.error(message); process.exit(1); };
const [target, ...rest] = process.argv.slice(2);
if (rest.length || (target && !target.endsWith('.md'))) stop('Usage: npm run overview [-- <file>.md]');
const out = target ? path.resolve(process.env.INIT_CWD ?? '.', target) : path.join(ROOT, 'overview.md');

// Only read, so that a damaged progress file is left for the site to deal with.
let data = {};
const progressFile = path.join(DATA_DIR, 'progress.json');
if (fs.existsSync(progressFile)) {
  try {
    data = JSON.parse(fs.readFileSync(progressFile, 'utf8'));
  } catch (e) {
    stop(`${progressFile} couldn't be read: ${e.message}`);
  }
}

const content = createContent(ROOT);
const [learn, drills, problems, questions, exercises, stages] = await Promise.all(
  [content.lessons(), content.drills(), content.problems(), content.questions(), content.exercises(), content.stages()]);
const issues = [learn, drills, problems, questions, exercises, stages].flatMap((x) => x.issues);
const text = overview({ tracks: learn.tracks, drills: drills.list, problems: problems.list, questions: questions.list, exercises: exercises.list, stages: stages.list, data });
fs.writeFileSync(out, text);
console.log(`Written to ${out} (${Math.round(text.length / 1024)} KB)`);
if (issues.length) console.log(`Left out ${issues.length} unfinished item(s):\n  ${issues.join('\n  ')}`);
