// Coding problems the user chose to see again after a number of days. Each is an exercise on the site
// (it has a kind and slug), or one from somewhere else (it may have a url). Finished ones are removed.
import { own } from './progress.js';
import { daysAfter, drillSchedule } from './review.js';

export const MAX_DAYS = 365;
const MAX_TITLE = 200;
const MAX_URL = 2000;

const same = (kind, slug) => (r) => r.kind === kind && r.slug === slug;

export const customTimer = (data, kind, slug) => (data.customReviews ?? []).find(same(kind, slug)) ?? null;

// Entries for plan() in review.js.
export const customEntries = (data) => (data.customReviews ?? []).map((item) => ({ type: 'custom', item, schedule: { due: item.due, missed: false } }));

// A drill's own schedule, unless the user has chosen a date for it.
export const drillReview = (data, slug) => (customTimer(data, 'drills', slug) ? null : drillSchedule(own(data.drills, slug)?.submissions ?? []));

// Called when an exercise is solved. Solving it before it's due leaves the timer alone.
export function finishCustom(data, kind, slug, at) {
  const timer = customTimer(data, kind, slug);
  if (timer && at >= timer.due) data.customReviews = data.customReviews.filter((r) => r !== timer);
}

// `titleOf(kind, slug)` returns the title of an exercise, or throws if there isn't one.
export function createCustomReviews({ store, titleOf, fail, now = Date.now }) {
  function dates(days) {
    if (!Number.isInteger(days) || days < 1 || days > MAX_DAYS) fail(400, `Choose a whole number of days from 1 to ${MAX_DAYS}`);
    return { days, due: daysAfter(now(), days) };
  }
  function outside({ title, url = '' }) {
    if (typeof title !== 'string' || !title.trim()) fail(400, 'Give the problem a name');
    if (title.length > MAX_TITLE) fail(400, `The name is limited to ${MAX_TITLE} characters`);
    if (typeof url !== 'string' || url.length > MAX_URL) fail(400, `The link must be text of up to ${MAX_URL} characters`);
    const link = url.trim();
    if (link && !(/^https?:\/\//i.test(link) && URL.canParse(link))) fail(400, 'The link must start with http:// or https://');
    return { title: title.trim(), ...(link && { url: link }) };
  }
  const find = (data, id) => (data.customReviews ?? []).find((r) => String(r.id) === id) ?? fail(404, 'That problem is no longer in your reviews');

  return {
    // Adding an exercise that already has a timer starts it again.
    async add({ kind, slug, days, ...rest }) {
      const when = dates(days);
      const item = kind === undefined ? outside(rest) : { kind, slug, title: await titleOf(kind, slug) };
      return store.update((data) => {
        const list = data.customReviews ??= [];
        const old = item.kind && list.find(same(kind, slug));
        if (old) return Object.assign(old, item, when);
        const added = { id: Math.max(now(), ...list.map((r) => r.id + 1)), ...item, ...when };
        list.push(added);
        return added;
      });
    },
    async change(id, { days }) {
      const when = dates(days);
      return store.update((data) => Object.assign(find(data, id), when));
    },
    remove(id) {
      return store.update((data) => {
        const item = find(data, id);
        data.customReviews = data.customReviews.filter((r) => r !== item);
        return {};
      });
    },
  };
}
