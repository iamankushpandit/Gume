/*
   SPDX-License-Identifier: GPL-3.0-or-later
   SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>

   Part of Braino! -- https://github.com/iamankushpandit/Gume
   Free software under GPL-3.0-or-later. Reusing any part of this file, in
   any work, must keep this notice, credit iamankushpandit as the
   author, and stay under the same licence with corresponding source
   offered. See LICENSE and NOTICE.md.
*/

/* The page's colour follows the reader on every page, as it does on Home: the
   part under the middle of the window sets it. tools/gen_site.py puts this
   file at the end of every page. Home's own chapters name their colours
   (data-bg) and index.template.html sets those, so its tab is passed over.

   Yellow and white are both read on these six, so none is lighter than the
   green. The first heading of a tab is its title, and stays on ink. */
(function () {
  var colours = ['#8a2f6b', '#1c6b45', '#2f33b5', '#7a3a12', '#5b2a86', '#0b5c5b'];
  var root = document.documentElement;
  var ink = getComputedStyle(root).getPropertyValue('--ink').trim();
  var waiting = false;
  function parts() {
    var tab = document.querySelector('.tabpanel:not([hidden])');
    if (tab && tab.id === 'panel-home') { return null; }
    var all = Array.prototype.slice.call((tab || document.querySelector('main') || document.body)
      .querySelectorAll('h2, h3.dev, h3.group, h3.game-group'));
    return tab ? all.slice(1) : all;
  }
  function paint() {
    waiting = false;
    var heads = parts(), at = -1;
    if (!heads) { root.style.removeProperty('--page'); root.style.removeProperty('--muted'); return; }
    heads.forEach(function (h, i) { if (h.getBoundingClientRect().top < innerHeight / 2) { at = i; } });
    var colour = at < 0 || scrollY < 40 ? ink : colours[at % colours.length];
    root.style.setProperty('--page', colour);
    /* Quiet words are a little brighter on a colour than on ink. */
    root.style.setProperty('--muted', colour === ink ? 'rgba(255,255,255,.66)' : 'rgba(255,255,255,.84)');
    document.body.style.backgroundColor = colour;
  }
  function soon() { if (!waiting) { waiting = true; setTimeout(paint, 60); } }
  document.body.style.transition = 'background-color .9s ease';
  ['scroll', 'resize', 'hashchange', 'load'].forEach(function (e) {
    addEventListener(e, soon, { passive: true });
  });
  paint();
})();
