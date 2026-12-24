// Runs setup-python.sh where the judge runs: in WSL on Windows, or directly on Linux.
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';

const script = fs.readFileSync(new URL('./setup-python.sh', import.meta.url), 'utf8').replaceAll('\r', '');
const [command, args] = process.platform === 'win32'
  ? ['wsl.exe', ['-d', process.env.WSL_DISTRO || 'Ubuntu', '--exec', 'bash', '-s']]
  : ['bash', ['-s']];
const { status, error } = spawnSync(command, args, { input: script, stdio: ['pipe', 'inherit', 'inherit'] });
if (error) console.error(error.message);
process.exit(status ?? 1);
