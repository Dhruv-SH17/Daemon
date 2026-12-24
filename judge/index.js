// Runs judge.py, through WSL on Windows or directly on Linux.
import { spawn } from 'node:child_process';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const DISTRO = process.env.WSL_DISTRO || 'Ubuntu';
const LIMIT_MS = 8 * 60 * 1000; // only reached if WSL hangs: judge.py has its own, shorter limits

function toLinuxPath(p) {
  if (process.platform !== 'win32') return p;
  const abs = path.resolve(p);
  return `/mnt/${abs[0].toLowerCase()}${abs.slice(2).replaceAll('\\', '/')}`;
}

// Resolves to judge.py's result object. Rejects if the judge itself could not run.
export function runJudge({ problemDir, code, mode, skipPerf = false, files = {} }) {
  const script = toLinuxPath(path.join(HERE, 'judge.py'));
  const [cmd, args] = process.platform === 'win32'
    ? ['wsl.exe', ['-d', DISTRO, '--exec', 'python3', script]]
    : ['python3', [script]];
  return new Promise((resolve, reject) => {
    const child = spawn(cmd, args, { windowsHide: true });
    const out = [], err = [];
    child.stdout.on('data', (d) => out.push(d));
    child.stderr.on('data', (d) => err.push(d));
    child.on('error', (e) => reject(new Error(`Could not start the judge: ${e.message}`)));
    child.stdin.on('error', () => {}); // the close handler reports an early exit
    let expired = false;
    const timer = setTimeout(() => { expired = true; child.kill(); }, LIMIT_MS);
    timer.unref();
    child.on('close', (rc) => {
      clearTimeout(timer);
      if (expired) return reject(new Error('The judge stopped responding. Try running "wsl --shutdown", then submit again.'));
      const text = Buffer.concat(out).toString('utf8');
      try {
        resolve(JSON.parse(text));
      } catch {
        const why = (Buffer.concat(err).toString('utf8') || text).replaceAll('\0', '').slice(-2000);
        reject(new Error(`The judge failed (exit ${rc}): ${why}`));
      }
    });
    child.stdin.end(JSON.stringify({ problemDir: toLinuxPath(problemDir), code, mode, skipPerf, files }));
  });
}
