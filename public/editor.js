import { closeBrackets, closeBracketsKeymap } from '@codemirror/autocomplete';
import { defaultKeymap, history, historyKeymap, indentWithTab } from '@codemirror/commands';
import { cpp } from '@codemirror/lang-cpp';
import { python } from '@codemirror/lang-python';
import { sql, SQLite } from '@codemirror/lang-sql';
import { bracketMatching, indentOnInput, indentUnit, syntaxHighlighting } from '@codemirror/language';
import { highlightSelectionMatches, search, searchKeymap } from '@codemirror/search';
import { EditorState } from '@codemirror/state';
import { drawSelection, EditorView, highlightActiveLine, highlightActiveLineGutter, keymap, lineNumbers } from '@codemirror/view';
import { highlighters } from './highlight.js';

const LANGUAGES = { cpp: ['C++', cpp], python: ['Python', python], sql: ['SQL', () => sql({ dialect: SQLite })] };

export function createEditor({ parent, text, onChange, language = 'cpp' }) {
  const [name, support] = LANGUAGES[language];
  const view = new EditorView({
    parent,
    state: EditorState.create({
      doc: text,
      extensions: [
        lineNumbers(), highlightActiveLineGutter(), highlightActiveLine(), history(), drawSelection(),
        indentUnit.of('    '), EditorState.tabSize.of(4), indentOnInput(), bracketMatching(), closeBrackets(),
        search({ top: true }), highlightSelectionMatches(),
        support(), highlighters.map((h) => syntaxHighlighting(h)),
        keymap.of([...closeBracketsKeymap, ...defaultKeymap, ...searchKeymap, ...historyKeymap, indentWithTab]),
        EditorView.contentAttributes.of({ 'aria-label': `${name} code. Press Escape, then Tab, to leave the editor.`, spellcheck: 'false' }),
        EditorView.updateListener.of((u) => { if (u.docChanged) onChange(); }),
      ],
    }),
  });
  // Line heights are wrong if they were measured before the font arrived.
  document.fonts.ready.then(() => view.requestMeasure());
  return {
    text: () => view.state.doc.toString(),
    // An ordinary edit, so Ctrl+Z brings the old code back.
    setText: (t) => view.dispatch({ changes: { from: 0, to: view.state.doc.length, insert: t }, selection: { anchor: 0 }, scrollIntoView: true }),
    jumpTo(line, column = 1) {
      const l = view.state.doc.line(Math.min(Math.max(line, 1), view.state.doc.lines));
      view.dispatch({ selection: { anchor: Math.min(l.from + column - 1, l.to) }, effects: EditorView.scrollIntoView(l.from, { y: 'center' }) });
      view.focus();
    },
    focus: () => view.focus(),
    destroy: () => view.destroy(),
  };
}
