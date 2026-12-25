import { classHighlighter, tagHighlighter, tags } from '@lezer/highlight';

// Turns code into tok-* classes, which style.css colours for each theme. Used by the editor and by code in the text.
export const highlighters = [classHighlighter, tagHighlighter([
  { tag: [tags.function(tags.variableName), tags.function(tags.propertyName)], class: 'tok-function' },
  { tag: tags.operator, class: 'tok-operator' },
])];
