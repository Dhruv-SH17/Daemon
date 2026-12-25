import { h } from './util.js';

// Logos of trading firms and funds that drift up the left of the Roadmap: a file in /firms, and its width divided by its height.
const FIRMS = [
  ['jane-street', 3.76], ['citadel-securities', 12.68], ['hudson-river-trading', 1.78], ['optiver', 3.73], ['imc', 5.5], ['jump-trading', 2.3], ['two-sigma', 5.11],
  ['five-rings', 1.74], ['de-shaw', 4.75], ['sig', 11.94], ['xtx-markets', 1.99], ['drw', 3.02], ['tower-research', 2.88], ['virtu', 3.18],
  ['g-research', 6.04], ['flow-traders', 20], ['point72', 2.86], ['akuna-capital', 3], ['old-mission', 3.84], ['millennium', 7.14], ['headlands', 8.21],
];
const KEY = 'firm-logos';

// Every logo covers about the same area, so that none looks bigger than the rest.
const logo = ([name, ratio]) => {
  const el = h('li', {}, h('span', {}));
  el.firstChild.style.cssText = `width: ${Math.sqrt(18 * ratio).toFixed(2)}rem; aspect-ratio: ${ratio}; --logo: url("/firms/${name}.svg")`;
  return el;
};

// Puts the logos beside a page. Returns the whole thing, and the button that shows or hides them. They're hidden until it's pressed.
export function withFirms(page) {
  let on = localStorage.getItem(KEY) === 'on';
  // Two copies, so that when the first has gone past, the second is where it started.
  const strip = h('div', { class: 'firms' }, h('p', {}, 'Striving for greatness'),
    h('div', { class: 'firms-list', 'aria-hidden': 'true' }, h('ul', {}, [...FIRMS, ...FIRMS].map(logo))));
  const el = h('div', {}, strip, page);
  const button = h('button', { type: 'button', class: 'quiet firms-button', onclick: () => {
    on = !on;
    try { if (on) localStorage.setItem(KEY, 'on'); else localStorage.removeItem(KEY); } catch { /* storage is full or off */ }
    draw();
  } });
  const draw = () => {
    el.className = on ? 'with-firms' : '';
    strip.hidden = !on;
    button.textContent = on ? 'Hide firm logos' : 'Show firm logos';
  };
  draw();
  return { el, button };
}
