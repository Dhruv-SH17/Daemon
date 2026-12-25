import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { after, test } from 'node:test';
import { fileURLToPath } from 'node:url';

const script = path.join(path.dirname(fileURLToPath(import.meta.url)), '..', 'scripts', 'connect-claude.js');
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'daemon-connect-'));
after(() => fs.rmSync(root, { recursive: true, force: true }));
let count = 0;

// A made-up user, with these settings files. Never the real one: LOCALAPPDATA and APPDATA are both replaced.
function user(files) {
  const home = path.join(root, String(++count)), env = { ...process.env, LOCALAPPDATA: path.join(home, 'Local'), APPDATA: path.join(home, 'Roaming') };
  delete env.DATA_DIR;
  for (const [name, text] of Object.entries(files)) {
    fs.mkdirSync(path.dirname(path.join(home, name)), { recursive: true });
    fs.writeFileSync(path.join(home, name), text);
  }
  return { run: (...args) => spawnSync(process.execPath, [script, ...args], { env, encoding: 'utf8' }), read: (name) => fs.readFileSync(path.join(home, name), 'utf8'), list: (name) => fs.readdirSync(path.join(home, name)) };
}
const NEW = 'Local/Claude-Data/claude_abc/claude_desktop_config.json', OLD = 'Roaming/Claude/claude_desktop_config.json';
const before = JSON.stringify({ preferences: { theme: 'dark' }, mcpServers: { other: { command: 'x' } } }, null, 2);

test('adds the server once, keeps every other setting, and can take it out again', () => {
  const u = user({ [NEW]: before, [OLD]: '{}' });
  assert.equal(u.run().status, 0);
  const { mcpServers, preferences } = JSON.parse(u.read(NEW));
  assert.deepEqual(preferences, { theme: 'dark' });
  assert.deepEqual(mcpServers.other, { command: 'x' });
  assert.deepEqual(mcpServers.daemon, { command: process.execPath, args: [path.join(path.dirname(script), 'mcp.js')] });
  assert.ok(fs.existsSync(mcpServers.daemon.args[0]));
  assert.equal(u.read(OLD), '{}'); // the app doesn't use this one when there's a newer one
  const [backup] = u.list(path.dirname(NEW)).filter((f) => f.includes('before-daemon'));
  assert.equal(u.read(path.join(path.dirname(NEW), backup)), before);

  assert.match(u.run().stdout, /already connected/);
  assert.equal(u.list(path.dirname(NEW)).length, 2);
  assert.equal(u.run('--remove').status, 0);
  assert.equal(u.read(NEW), before);
});

test('finds the older places, and leaves a file it cannot read alone', () => {
  const old = user({ [OLD]: '{}' });
  old.run();
  assert.ok(JSON.parse(old.read(OLD)).mcpServers.daemon);
  old.run('--remove');
  assert.equal(old.read(OLD), '{}');
  const broken = user({ [NEW]: '{"preferences": ' });
  assert.equal(broken.run().status, 1);
  assert.equal(broken.read(NEW), '{"preferences": ');
  const none = user({}).run();
  assert.ok(none.status === 1 && /Edit Config/.test(none.stderr));
});
