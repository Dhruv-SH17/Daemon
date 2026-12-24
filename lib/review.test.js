import assert from 'node:assert/strict';
import test from 'node:test';
import { daysAfter, drillSchedule, plan, quickSchedule } from './review.js';

const start = new Date(2026, 2, 2, 15, 30).getTime();
const on = (day, hour = 12) => new Date(2026, 2, 2 + day, hour).getTime();
const right = (day, hour) => ({ at: on(day, hour), correct: true });
const wrong = (day, hour) => ({ at: on(day, hour), correct: false });
const due = (s) => Math.round((s.due - daysAfter(start, 0)) / 86_400_000);

test('nothing is scheduled until it has been answered', () => {
  assert.equal(quickSchedule([]), null);
  assert.equal(drillSchedule([{ at: start, status: 'failed' }]), null);
});

test('gaps grow with each review that goes well, and then stay at the longest', () => {
  const attempts = [], days = [];
  for (let day = 0, i = 0; i < 7; i++) {
    attempts.push(right(day));
    day = due(quickSchedule(attempts));
    days.push(day);
  }
  assert.deepEqual(days, [3, 10, 26, 61, 151, 241, 331]);
});

test('a wrong answer comes back the next day and starts the gaps again', () => {
  const missed = quickSchedule([right(0), right(3), wrong(10)]);
  assert.deepEqual([due(missed), missed.missed, missed.level], [11, true, 0]);
  const fixed = quickSchedule([right(0), right(3), wrong(10), right(11)]);
  assert.deepEqual([due(fixed), fixed.missed], [14, false]);
});

test('a right answer before the due day changes nothing', () => {
  assert.equal(due(quickSchedule([right(0), right(1), right(2)])), 3);
  assert.equal(quickSchedule([wrong(0, 10), right(0, 11)]).missed, true);
  assert.equal(due(quickSchedule([right(0), right(3, 0)])), 10); // ready from midnight
});

test('attempts are put in order first', () => {
  assert.equal(quickSchedule([wrong(5), right(0)]).missed, true);
});

test('days follow the calendar', () => {
  for (const d of [0, 1, 27, 28, 200, 240]) assert.equal(new Date(daysAfter(on(0, 23), d)).getHours(), 0);
});

test('drills count accepted submissions, and a struggle repeats the gap', () => {
  const s = (day, status) => ({ at: on(day), status });
  assert.equal(due(drillSchedule([s(0, 'failed'), s(0, 'failed'), s(0, 'failed'), s(0, 'accepted')])), 7);
  assert.equal(due(drillSchedule([s(0, 'accepted'), s(7, 'failed'), s(7, 'accepted')])), 28);
  assert.equal(due(drillSchedule([s(0, 'accepted'), s(7, 'failed'), s(7, 'failed'), s(7, 'failed'), s(7, 'accepted')])), 14);
  assert.equal(due(drillSchedule([s(0, 'accepted'), s(7, 'compile_error'), s(7, 'compile_error'), s(7, 'compile_error'), s(7, 'accepted')])), 28);
  assert.equal(due(drillSchedule([s(0, 'accepted'), s(2, 'accepted')])), 7);
});

test('the plan puts mistakes first, then the longest overdue, and limits a session', () => {
  const entry = (id, attempts) => ({ type: 'check', id, schedule: quickSchedule(attempts) });
  const p = plan([entry('later', [right(9)]), entry('new', []), entry('old', [right(0)]), entry('older', [right(-5)]), entry('missed', [wrong(8)])], on(10));
  assert.deepEqual(p.quick.map((e) => e.id), ['missed', 'older', 'old']);
  assert.deepEqual([p.quickDue, p.missedDue, p.tracked, p.drillsDue], [3, 1, 4, 0]);
  assert.deepEqual(p.forecast.map((d) => d.count), [0, 1, 0, 0, 0, 0, 0]);
  const many = plan(Array.from({ length: 50 }, (_, i) => entry(`q${i}`, [right(0)])), on(10));
  assert.deepEqual([many.quick.length, many.quickDue], [20, 50]);
});
