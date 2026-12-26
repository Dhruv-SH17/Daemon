// Progress storage: one JSON file, re-read and rewritten for every update.
// Updates are synchronous, so two requests can never interleave between the read and the write.
import fs from 'node:fs';
import path from 'node:path';

const stamp = () => new Date().toISOString().replace(/[:.]/g, '-');
const isObject = (v) => v !== null && typeof v === 'object' && !Array.isArray(v);

// Windows briefly locks files that an indexer or virus scanner has open.
function retry(fn) {
  for (let i = 0; ; i++) {
    try {
      return fn();
    } catch (e) {
      if (i === 9 || !['EPERM', 'EBUSY', 'EACCES'].includes(e.code)) throw e;
      Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 20);
    }
  }
}

const DAY = 86_400_000;
const DAILY = /^progress-(\d{4})-(\d\d)-(\d\d)\.json$/; // the copies in backups/
const KEEP_DAYS = 7;
const dayOf = (at) => { const d = new Date(at); return new Date(d.getFullYear(), d.getMonth(), d.getDate()); };

// Everything solved or answered correctly, as "kind/id".
const finished = (data) => [
  ...['problems', 'drills', 'debugging', 'project'].flatMap((kind) => Object.entries(data[kind] ?? {})
    .filter(([, p]) => p.submissions?.some((s) => s.status === 'accepted')).map(([slug]) => `${kind}/${slug}`)),
  ...['checks', 'mcq'].flatMap((kind) => Object.entries(data[kind] ?? {}).filter(([, x]) => x.attempts?.some((a) => a.correct)).map(([id]) => `${kind}/${id}`)),
];

const empty = () => ({ version: 1, problems: {}, mcq: {} });
const isProgress = (data) => isObject(data) && isObject(data.problems) && isObject(data.mcq);

// Progress for a program that must never change it. Updates are made to a copy in memory, and never saved.
export function readSnapshot(dir) {
  const file = path.join(dir, 'progress.json');
  let data;
  try {
    data = JSON.parse(retry(() => fs.readFileSync(file, 'utf8')));
  } catch (e) {
    if (e.code === 'ENOENT') data = empty();
    else throw new Error(`The progress file couldn't be read: ${e.message}`);
  }
  if (!isProgress(data)) throw new Error('The progress file is damaged. Open the site, which keeps a copy and starts a new one.');
  return { read: () => data, update: (fn) => fn(data) };
}

export function createStore(dir, { now = Date.now } = {}) {
  const file = path.join(dir, 'progress.json');
  const backups = path.join(dir, 'backups');
  let copied = ''; // the last day that a copy was made

  const parse = (f) => { try { const d = JSON.parse(retry(() => fs.readFileSync(f, 'utf8'))); return isProgress(d) ? d : null; } catch { return null; } };

  // The daily copies, newest first.
  function dailyCopies() {
    if (!fs.existsSync(backups)) return [];
    return fs.readdirSync(backups).map((name) => ({ name, file: path.join(backups, name), match: name.match(DAILY) })).filter((c) => c.match)
      .map(({ match: [, y, m, d], ...c }) => ({ ...c, day: new Date(y, m - 1, d) })).sort((a, b) => b.day - a.day);
  }

  // Keeps a copy of `data`, the progress before the first change of each day, and deletes copies over a week old.
  // An old copy stays if it has finished work that's in neither the progress file nor a newer copy.
  function backUp(data) {
    const today = dayOf(now());
    const name = `progress-${today.getFullYear()}-${String(today.getMonth() + 1).padStart(2, '0')}-${String(today.getDate()).padStart(2, '0')}.json`;
    if (copied === name) return;
    try {
      const target = path.join(backups, name);
      if (fs.existsSync(file) && !fs.existsSync(target)) {
        fs.mkdirSync(backups, { recursive: true });
        fs.writeFileSync(`${target}.tmp`, JSON.stringify(data));
        retry(() => fs.renameSync(`${target}.tmp`, target));
      }
      const safe = new Set(finished(data));
      for (const c of dailyCopies()) {
        const old = Math.round((today - c.day) / DAY) >= KEEP_DAYS;
        const work = finished(parse(c.file) ?? {});
        if (old && work.every((w) => safe.has(w))) retry(() => fs.unlinkSync(c.file));
        else work.forEach((w) => safe.add(w));
      }
      copied = name;
    } catch (e) {
      console.error(`Today's backup couldn't be made: ${e.message}`); // never stops the user's work from being saved
    }
  }

  // An unused name, so a backup never replaces an earlier one.
  function backupName(kind) {
    const base = `progress.${kind}-${stamp()}`;
    let name = `${base}.json`;
    for (let i = 2; fs.existsSync(path.join(dir, name)); i++) name = `${base}-${i}.json`;
    return name;
  }

  function write(data) {
    fs.mkdirSync(dir, { recursive: true });
    const tmp = `${file}.${process.pid}.tmp`;
    const fd = fs.openSync(tmp, 'w');
    try {
      fs.writeFileSync(fd, JSON.stringify(data));
      fs.fsyncSync(fd);
    } finally {
      fs.closeSync(fd);
    }
    retry(() => fs.renameSync(tmp, file));
  }

  function read() {
    let text;
    try {
      text = retry(() => fs.readFileSync(file, 'utf8'));
    } catch (e) {
      if (e.code === 'ENOENT') return empty();
      throw e; // unreadable is not the same as damaged: leave it alone and report the error
    }
    try {
      const data = JSON.parse(text);
      if (isProgress(data)) return data;
    } catch { /* handled below */ }

    // Damaged: move it aside under a new name, go back to the newest daily copy, and tell the user.
    const backup = backupName('damaged');
    retry(() => fs.renameSync(file, path.join(dir, backup)));
    const copy = dailyCopies().map((c) => ({ ...c, data: parse(c.file) })).find((c) => c.data);
    const data = copy?.data ?? empty();
    data.notice = `Your progress file couldn't be read, so ${copy ? `the copy from ${copy.day.toLocaleDateString('en-GB', { day: 'numeric', month: 'long' })} has been put back. Anything since then is missing` : 'progress has started again from empty'}. The damaged file was kept as ${path.join(dir, backup)}.`;
    write(data);
    console.error(data.notice);
    return data;
  }

  return {
    read,
    update(fn) {
      const data = read();
      backUp(data);
      const result = fn(data);
      write(data);
      return result;
    },
    // The user's own writing, real interviews, interview date and review timers aren't progress, so they stay.
    reset() {
      const { stories, notes, plan, realInterviews, customReviews } = read(); // also moves a damaged file aside first
      let backup = null;
      if (fs.existsSync(file)) {
        backup = path.join(dir, backupName('backup'));
        fs.copyFileSync(file, backup, fs.constants.COPYFILE_EXCL);
      }
      write({ ...empty(), ...(stories && { stories }), ...(notes && { notes }), ...(plan && { plan }), ...(realInterviews && { realInterviews }), ...(customReviews && { customReviews }) });
      return backup;
    },
  };
}
