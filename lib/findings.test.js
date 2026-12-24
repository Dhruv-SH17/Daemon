import assert from 'node:assert/strict';
import test from 'node:test';
import { findingsIssue, markNotes } from './findings.js';

const finding = (lines, extra = {}) => ({ title: 'T', kind: 'bug', lines, why: 'Because', ...extra });

test('a note counts at the lines of a finding, or right beside them', () => {
  const { findings, notes } = markNotes([finding([[10, 12]]), finding([[30, 30], [50, 51]]), finding([[70, 70]])],
    [{ line: 9, text: 'a' }, { line: 52, text: 'b' }, { line: 68, text: 'c' }]);
  assert.deepEqual(findings.map((f) => f.found), [true, true, false]);
  assert.deepEqual(notes.map((n) => n.matched), [true, true, false]);
});

test('findings are checked', () => {
  assert.equal(findingsIssue([finding([[1, 5]])], 5), null);
  assert.match(findingsIssue([], 5), /must be a list/);
  assert.match(findingsIssue([finding([[1, 6]])], 5), /finding 1 has a bad range/);
  assert.match(findingsIssue([finding([[3, 2]])], 5), /bad range/);
  assert.match(findingsIssue([finding([])], 5), /no lines/);
  assert.match(findingsIssue([finding([[1, 1]], { kind: 'typo' })], 5), /needs a kind/);
});
