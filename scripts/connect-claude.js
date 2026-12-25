// Tells the Claude desktop app on Windows how to start scripts/mcp.js, by adding it to the app's own settings file.
// Usage: npm run connect-claude [-- --remove]
// Every other setting is kept, and the old file is copied first.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const NAME = 'daemon', FILE = 'claude_desktop_config.json';
const stop = (message) => { console.error(message); process.exit(1); };
const args = process.argv.slice(2);
if (args.some((a) => a !== '--remove')) stop('Usage: npm run connect-claude [-- --remove]');
const remove = args.includes('--remove');

const entry = {
  command: process.execPath,
  args: [path.join(path.dirname(fileURLToPath(import.meta.url)), 'mcp.js')],
  ...(process.env.DATA_DIR && { env: { DATA_DIR: path.resolve(process.env.INIT_CWD ?? '.', process.env.DATA_DIR) } }),
};

// Where the app may keep its settings, newest layout first. It uses the first that exists.
function settingsFile() {
  const { LOCALAPPDATA: local, APPDATA: roaming } = process.env;
  const inside = (dir, ...rest) => (fs.existsSync(dir) ? fs.readdirSync(dir).filter((d) => /^claude_/i.test(d)).map((d) => path.join(dir, d, ...rest)) : []);
  const folders = [
    ...(local ? inside(path.join(local, 'Claude-Data')) : []),
    ...(roaming ? [path.join(roaming, 'Claude')] : []),
    ...(local ? inside(path.join(local, 'Packages'), 'LocalCache', 'Roaming', 'Claude') : []),
  ];
  return folders.map((d) => path.join(d, FILE)).find((f) => fs.existsSync(f));
}

const file = settingsFile();
if (!file) {
  stop(`${FILE} wasn't found. In the Claude desktop app, open Settings, then Developer, then Edit Config, and add this:\n\n${JSON.stringify({ mcpServers: { [NAME]: entry } }, null, 2)}`);
}
const text = fs.readFileSync(file, 'utf8');
let settings;
try {
  settings = text.trim() ? JSON.parse(text.replace(/^\uFEFF/, '')) : {};
} catch (e) {
  stop(`${file} isn't valid JSON, so it was left alone: ${e.message}`);
}
if (settings === null || typeof settings !== 'object' || Array.isArray(settings)) stop(`${file} isn't a settings file, so it was left alone.`);

const { [NAME]: current, ...others } = settings.mcpServers ?? {};
if (remove ? !current : JSON.stringify(current) === JSON.stringify(entry)) {
  console.log(remove ? "Claude wasn't connected, so nothing was changed." : 'Claude is already connected, so nothing was changed.');
  process.exit(0);
}
const backup = path.join(path.dirname(file), `claude_desktop_config.before-daemon-${new Date().toISOString().replace(/[:.]/g, '-')}.json`);
fs.copyFileSync(file, backup, fs.constants.COPYFILE_EXCL);
const servers = remove ? others : { ...others, [NAME]: entry };
const { mcpServers, ...rest } = settings;
const next = Object.keys(servers).length ? { ...settings, mcpServers: servers } : rest;
const temporary = `${file}.${process.pid}.tmp`;
fs.writeFileSync(temporary, JSON.stringify(next, null, 2));
fs.renameSync(temporary, file);

console.log(`${remove ? 'Removed Daemon from' : 'Added Daemon to'} ${file}
The old settings were copied to ${backup}
Now quit Claude fully (right-click its icon next to the clock, then Quit), and open it again.`);
