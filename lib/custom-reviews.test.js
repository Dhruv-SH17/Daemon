import assert from 'node:assert/strict';
import test from 'node:test';
import { createCustomReviews, customEntries, customTimer, drillReview, finishCustom } from './custom-reviews.js';
import { daysAfter, plan } from './review.js';

const start = new Date(2026, 2, 2, 15, 30).getTime();
const on = (day, hour = 12) => new Date(2026, 2, 2 + day, hour).getTime();

function setup(data = {}) {
  const fail = (status, message) => { throw Object.assign(new Error(message), { status }); };
  const store = { read: () => data, update: (fn) => fn(data) };
  const titleOf = async (kind, slug) => (slug === 'known' ? 'Known' : fail(404, 'No such problem'));
  return { data, reviews: createCustomReviews({ store, titleOf, fail, now: () => start }) };
}

test('a problem stays hidden until the day chosen, from midnight', async () => {
  const { data, reviews } = setup();
  await reviews.add({ title: ' Two sum ', url: 'https://example.com/two-sum', days: 5 });
  assert.equal(plan(customEntries(data), on(4, 23)).customDue, 0);
  const due = plan(customEntries(data), on(5, 0));
  assert.deepEqual([due.customDue, due.quickDue, due.drillsDue, due.custom[0].item.title], [1, 0, 0, 'Two sum']);
});

test('only solving it once it is due finishes it', async () => {
  const { data, reviews } = setup();
  await reviews.add({ kind: 'problems', slug: 'known', days: 5 });
  finishCustom(data, 'problems', 'known', on(4));
  finishCustom(data, 'drills', 'known', on(6));
  assert.equal(customTimer(data, 'problems', 'known').title, 'Known');
  finishCustom(data, 'problems', 'known', on(5));
  assert.equal(customTimer(data, 'problems', 'known'), null);
});

test('a timer on a drill replaces its own schedule until it is finished', async () => {
  const { data, reviews } = setup({ drills: { known: { submissions: [{ at: on(-30), status: 'accepted' }] } } });
  assert.ok(drillReview(data, 'known').due < start);
  await reviews.add({ kind: 'drills', slug: 'known', days: 10 });
  assert.equal(drillReview(data, 'known'), null);
  finishCustom(data, 'drills', 'known', on(10));
  assert.ok(drillReview(data, 'known'));
});

test('adding the same exercise again restarts its timer, and dates can be changed or removed', async () => {
  const { data, reviews } = setup();
  await reviews.add({ kind: 'problems', slug: 'known', days: 5 });
  const { id } = await reviews.add({ kind: 'problems', slug: 'known', days: 9 });
  const other = await reviews.add({ title: 'Other', days: 1 });
  assert.equal(data.customReviews.length, 2);
  assert.notEqual(id, other.id);
  assert.equal(data.customReviews[0].due, daysAfter(start, 9));
  await reviews.change(String(id), { days: 2 });
  assert.equal(data.customReviews[0].due, daysAfter(start, 2));
  reviews.remove(String(id));
  assert.deepEqual(data.customReviews.map((r) => r.title), ['Other']);
  assert.throws(() => reviews.remove(String(id)), { status: 404 });
});

test('bad input is refused', async () => {
  const { data, reviews } = setup();
  for (const days of [0, -1, 1.5, 366, '7', undefined]) await assert.rejects(reviews.add({ title: 'x', days }), { status: 400 });
  await assert.rejects(reviews.add({ title: ' ', days: 1 }), { status: 400 });
  await assert.rejects(reviews.add({ title: 'x', url: 'javascript:alert(1)', days: 1 }), { status: 400 });
  await assert.rejects(reviews.add({ kind: 'problems', slug: 'missing', days: 1 }), { status: 404 });
  assert.equal(data.customReviews, undefined);
});
