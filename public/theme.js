// Loaded before the page is drawn, so the saved theme never flashes.
(() => {
  const saved = localStorage.getItem('theme');
  if (saved === 'light' || saved === 'dark') document.documentElement.dataset.theme = saved;
})();
