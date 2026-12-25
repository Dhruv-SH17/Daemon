import { api, h, toast } from './util.js';

const LONGEST = 20_000; // as in server.js

// The user's own notes on a lesson, saved a moment after each change. The browser keeps them too until the server has them.
export function noteBox(slug, saved, signal) {
  const key = `note:${slug}`;
  const store = (fn) => { try { return fn(); } catch { return null; } }; // storage may be full or off
  const kept = store(() => localStorage.getItem(key));
  let timer, running = false;
  const label = h('span', { class: 'muted save-state', role: 'status' });
  const box = h('textarea', { rows: 5, maxlength: LONGEST, 'aria-labelledby': 'notes-title', placeholder: 'What you want to remember, in your own words', value: kept ?? saved });

  async function flush() {
    clearTimeout(timer);
    if (running) return;
    running = true;
    try {
      while (box.value !== saved) {
        const text = box.value;
        await api('PUT', `/api/notes/${slug}`, { text });
        saved = text;
      }
      store(() => localStorage.removeItem(key));
      label.textContent = 'Saved';
    } catch (e) {
      label.textContent = 'Not saved';
      if (e.status === 0 && !signal.aborted) timer = setTimeout(flush, 5000); // the server is down
      else toast(`Your notes couldn't be saved. ${e.message}`);
    } finally {
      running = false;
    }
  }
  function grow() {
    box.style.height = 'auto';
    box.style.height = `${Math.min(box.scrollHeight + 2, innerHeight * 0.7)}px`;
  }
  box.addEventListener('input', () => {
    store(() => localStorage.setItem(key, box.value));
    label.textContent = 'Saving…';
    grow();
    clearTimeout(timer);
    timer = setTimeout(flush, 800);
  });
  addEventListener('pagehide', () => { if (box.value !== saved) api('PUT', `/api/notes/${slug}`, { text: box.value }, { keepalive: true }).catch(() => {}); }, { signal });
  signal.addEventListener('abort', () => { if (box.value !== saved) flush(); });
  if (kept !== null && kept !== saved) flush(); // from last time
  setTimeout(() => { if (box.value) grow(); }); // once it's on the page
  return h('section', { class: 'notes' }, h('div', { class: 'title-row' }, h('h2', { id: 'notes-title' }, 'Your notes'), label), box);
}
