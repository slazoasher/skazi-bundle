'use strict';
(() => {
  const menu = document.getElementById('mobile-menu');
  if (menu) {
    const header = menu.closest('header');
    menu.addEventListener('click', () => {
      const open = menu.getAttribute('aria-expanded') !== 'true';
      menu.setAttribute('aria-expanded', String(open));
      header.classList.toggle('menu-open', open);
    });
    for (const link of document.querySelectorAll('#main-navigation a')) {
      link.addEventListener('click', () => {
        menu.setAttribute('aria-expanded', 'false');
        header.classList.remove('menu-open');
      });
    }
  }

  const button = document.querySelector('[data-preview-src]');
  if (!button) return;
  const icons = {
    play: '<svg class="media-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="m8 5 11 7-11 7z"/></svg>',
    stop: '<svg class="media-icon" viewBox="0 0 24 24" aria-hidden="true"><rect x="6" y="6" width="12" height="12" rx="1.7"/></svg>'
  };
  let audio = null;
  const render = (playing, text) => {
    button.setAttribute('aria-pressed', String(playing));
    button.innerHTML = (playing ? icons.stop : icons.play) + '<span>' + text + '</span>';
  };
  button.addEventListener('click', async () => {
    if (!audio) {
      audio = new Audio(button.dataset.previewSrc);
      audio.preload = 'auto';
      audio.addEventListener('ended', () => render(false, 'Play concept preview'));
    }
    if (!audio.paused) {
      audio.pause();
      audio.currentTime = 0;
      render(false, 'Play concept preview');
      return;
    }
    try {
      await audio.play();
      render(true, 'Stop concept preview');
    } catch {
      render(false, 'Audio unavailable');
    }
  });
  addEventListener('pagehide', () => audio?.pause());
})();
