import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { createContent } from './content.js';
import { createMocks, KINDS } from './mocks.js';
import { createStore } from './store.js';

const content = createContent(path.join(path.dirname(fileURLToPath(import.meta.url)), '..'));
const fail = (status, message) => { throw Object.assign(new Error(message), { status }); };

test('every kind of interview has all its parts, with code in C++ only', async () => {
  const languages = new Map([...(await content.drills()).list, ...(await content.problems()).list].map((x) => [x.slug, x.language]));
  for (const [kind, { parts }] of Object.entries(KINDS)) {
    const store = createStore(fs.mkdtempSync(path.join(os.tmpdir(), 'daemon-mocks-')));
    await createMocks({ content, store, fail, views: {} }).start(kind);
    const { items } = store.read().mocks[0];
    for (const type of ['question', 'check', 'drill', 'problem']) {
      const want = parts.filter((p) => p.type === type).reduce((n, p) => n + p.count, 0);
      assert.equal(items.filter((i) => i.type === type).length, want, `${kind}: ${type}`);
    }
    for (const i of items) if (['drill', 'problem'].includes(i.type)) assert.equal(languages.get(i.id), 'cpp', i.id);
  }
});
