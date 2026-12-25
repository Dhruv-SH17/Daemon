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

export function createStore(dir) {
  const file = path.join(dir, 'progress.json');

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

    // Damaged: move it aside under a new name, then start again and tell the user.
    const backup = backupName('damaged');
    retry(() => fs.renameSync(file, path.join(dir, backup)));
    const data = empty();
    data.notice = `Your progress file couldn't be read, so progress has started again from empty. The damaged file was kept as ${path.join(dir, backup)}.`;
    write(data);
    console.error(data.notice);
    return data;
  }

  return {
    read,
    update(fn) {
      const data = read();
      const result = fn(data);
      write(data);
      return result;
    },
    // Stories are the user's own writing rather than progress, so they stay.
    reset() {
      const { stories } = read(); // also moves a damaged file aside first
      let backup = null;
      if (fs.existsSync(file)) {
        backup = path.join(dir, backupName('backup'));
        fs.copyFileSync(file, backup, fs.constants.COPYFILE_EXCL);
      }
      write({ ...empty(), ...(stories && { stories }) });
      return backup;
    },
  };
}
