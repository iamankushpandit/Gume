/*
   SPDX-License-Identifier: GPL-3.0-or-later
   SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>

   Part of Braino! -- https://github.com/iamankushpandit/Gume
   Free software under GPL-3.0-or-later. Reusing any part of this file, in
   any work, must keep this notice, credit iamankushpandit as the
   author, and stay under the same licence with corresponding source
   offered. See LICENSE and NOTICE.md.
*/

/* The page has depth: shapes stand behind it at three distances, and the near
   ones pass faster than the far ones as the reader scrolls. They come out of
   Braino's own games and keys -- a d-pad, dice, a chess pawn, a letter to
   trace, a pie in quarters, a sign, a planet, the figure of Human Body, an element, a letter tile,
   a clock, a note, a coin, a leaf, a bulb -- drawn here in thin white lines, with
   the things Braino runs on and Braino's own mark, all so faint that they take the page's colour
   (colours.js) and never argue with the words over them. tools/gen_site.py puts this file at the end of
   every page; take it out there and the page is flat again.

   Only transforms move, so nothing is laid out or painted again; and for a
   reader who asks for less motion the shapes stand still. */
(function () {
  var still = matchMedia('(prefers-reduced-motion: reduce)');
  var layers = [                       /* far, middle, near */
    { n: 8, size: [28, 54], speed: 0.06, sway: 6, alpha: 0.10, blur: 1.6 },
    { n: 5, size: [80, 140], speed: 0.18, sway: 16, alpha: 0.085, blur: 0.4 },
    { n: 2, size: [220, 320], speed: 0.42, sway: 34, alpha: 0.075, blur: 0 }
  ];
  /* Each in a box of 100 by 100, in white lines. */
  var word = function (x, y, size, text) {
    return '<text x="' + x + '" y="' + y + '" font-size="' + size + '" font-weight="800" text-anchor="middle"'
      + ' font-family="system-ui, sans-serif" stroke="none" fill="rgba(255,255,255,.8)">' + text + '</text>';
  };
  var LINES = [
    '<circle cx="50" cy="50" r="43"/><circle cx="50" cy="50" r="2.5"/><path d="M50 50V23M50 50l17 10" stroke-width="4"/><path d="M50 9v8M50 83v8M9 50h8M83 50h8M70.5 14.5l-2.5 4.3M85.5 29.5l-4.3 2.5M85.5 70.5l-4.3-2.5M70.5 85.5l-2.5-4.3M29.5 85.5l2.5-4.3M14.5 70.5l4.3-2.5M14.5 29.5l4.3 2.5M29.5 14.5l2.5 4.3"/>',
    /* the figure of Human Body: Wikimedia Commons, public domain (NOTICE.md) */
    '<path d="M58.2 96.9 57.2 95.3 55.6 87.8 55.8 85.1 54.1 77.0 53.8 71.4 52.6 68.0 52.2 63.5 50.8 56.5 49.4 56.9 48.7 61.0 48.2 68.0 47.2 71.4 47.4 76.6 46.1 82.9 46.2 87.0 44.9 94.3 44.3 95.8 43.5 96.0 43.0 95.7 43.1 94.7 42.6 95.6 42.1 95.8 40.9 94.8 40.5 93.8 40.8 92.1 43.2 87.9 43.5 85.4 42.4 75.6 43.0 66.0 40.9 51.7 41.1 47.2 42.4 38.1 42.2 33.1 41.0 39.2 36.2 51.6 35.7 56.0 36.1 59.0 35.5 59.0 34.8 56.3 34.4 60.0 33.8 60.1 33.7 56.7 33.5 60.3 32.9 60.5 32.6 57.2 32.4 59.6 31.7 59.5 31.9 54.5 30.6 55.5 29.4 55.4 33.6 51.1 36.0 39.4 37.4 35.1 38.1 25.2 38.8 22.1 39.8 21.0 42.9 19.6 45.9 18.1 46.7 17.1 46.8 15.2 45.1 10.6 45.5 9.5 45.2 6.8 46.1 5.0 47.5 3.5 49.2 3.0 51.5 3.1 53.7 4.8 54.4 6.3 54.2 9.7 54.6 10.7 54.1 12.4 53.4 12.8 53.0 14.5 53.3 16.9 54.3 18.0 59.8 20.7 61.5 22.3 62.1 25.1 62.8 35.1 64.3 39.8 65.5 47.1 66.9 51.4 70.6 55.4 69.7 55.7 68.4 54.7 68.7 59.3 68.4 59.6 68.0 59.4 67.5 56.3 67.3 60.3 66.7 60.1 66.5 56.6 66.2 60.0 65.5 59.9 65.5 56.2 65.1 58.8 64.5 58.7 64.1 52.0 59.1 39.4 57.9 32.4 57.3 37.9 59.4 52.1 57.8 67.4 58.9 75.0 58.4 86.0 58.8 88.7 61.4 92.9 61.6 93.9 60.6 96.2 58.2 96.9Z"/>',
    /* the signs in the header: Wi-Fi, Bluetooth, the gear, the padlock */
    '<path d="M10 40a58 58 0 0 1 80 0M24 55a38 38 0 0 1 52 0M38 69a18 18 0 0 1 24 0" fill="none" stroke-width="5"/><circle cx="50" cy="82" r="5" fill="#fff"/>',
    /* Trace: a letter in dots, begun, with the arrow that says where to go */
    '<circle cx="14" cy="88" r="2.6"/><circle cx="19.1" cy="76.9" r="2.6"/><circle cx="24.3" cy="65.7" r="2.6"/><circle cx="29.4" cy="54.6" r="2.6"/><circle cx="34.6" cy="43.4" r="2.6"/><circle cx="39.7" cy="32.3" r="2.6"/><circle cx="44.9" cy="21.1" r="2.6"/><circle cx="50" cy="10" r="2.6"/><circle cx="55.1" cy="21.1" r="2.6"/><circle cx="60.3" cy="32.3" r="2.6"/><circle cx="65.4" cy="43.4" r="2.6"/><circle cx="70.6" cy="54.6" r="2.6"/><circle cx="75.7" cy="65.7" r="2.6"/><circle cx="80.9" cy="76.9" r="2.6"/><circle cx="86" cy="88" r="2.6"/><circle cx="41.5" cy="52" r="2.6"/><circle cx="50" cy="52" r="2.6"/><circle cx="58.5" cy="52" r="2.6"/><path d="M14 88 34.6 43.4" stroke-width="6"/><path d="M20 40l12-24M22 21l10-5 2 11"/>',
    /* Space: Saturn, and a small moon */
    '<circle cx="50" cy="50" r="24"/><path d="M29 60C12 70 3 77 6 82c5 8 32-3 57-19s39-34 34-42c-3-5-13-2-28 5"/><path d="M27 43c14 4 30 3 45-3M30 63c12 2 26 0 39-6"/><circle cx="17" cy="22" r="5"/>',
    /* Calendar: the days in rows, one of them marked */
    '<rect x="9" y="16" width="82" height="76" rx="9"/><path d="M9 36h82M30 8v15M70 8v15"/><rect x="18" y="44" width="9" height="9" rx="2"/><rect x="32" y="44" width="9" height="9" rx="2"/><rect x="46" y="44" width="9" height="9" rx="2"/><rect x="60" y="44" width="9" height="9" rx="2"/><rect x="74" y="44" width="9" height="9" rx="2"/><rect x="18" y="59.5" width="9" height="9" rx="2"/><rect x="32" y="59.5" width="9" height="9" rx="2"/><rect x="46" y="59.5" width="9" height="9" rx="2"/><rect x="60" y="59.5" width="9" height="9" rx="2" fill="#fff"/><rect x="74" y="59.5" width="9" height="9" rx="2"/><rect x="18" y="75" width="9" height="9" rx="2"/><rect x="32" y="75" width="9" height="9" rx="2"/><rect x="46" y="75" width="9" height="9" rx="2"/><rect x="60" y="75" width="9" height="9" rx="2"/><rect x="74" y="75" width="9" height="9" rx="2"/>',
    '<path d="M28 30 71 70 50 91V9l21 21-43 40" fill="none" stroke-width="4"/>',
    /* Sign ABC: the hand that says I love you -- thumb, first and little finger */
    '<path d="M36 94V74C28 66 20 57 13 50c-6-6 2-14 9-8l12 11V14c0-9 12-9 12 0v30c1-6 11-6 12 0 1-5 11-5 12 1V24c0-9 12-9 12 0v38c0 12-4 18-10 24v8Z"/><path d="M46 44v14M58 45v13M70 46v12M46 58c4 4 20 4 24 0"/>',
    /* Fractions: three quarters of a pie */
    '<circle cx="47" cy="53" r="40"/><path d="M47 13v80M7 53h80"/><path d="M47 53V13A40 40 0 1 0 87 53Z" fill="rgba(255,255,255,.35)"/>' + word(82, 20, 20, '3/4'),
    /* Cursive: a word written along its line */
    '<path d="M4 62c10 0 18-14 18-26 0-8-8-8-8 2 0 14 2 26 9 26 7 0 9-14 15-16-8 4-9 16-2 16 6 0 8-8 8-16-1 10 1 16 6 16 7 0 9-16 14-16 4 0-1 16 4 16 5 0 6-16 12-16 5 0-1 16 6 16 4 0 7-3 10-7"/><path d="M4 70h92M4 34h92" stroke-dasharray="1.5 5"/>',
    '<path d="M42.7 20.9 43.4 8.5 56.6 8.5 57.3 20.9 65.5 24.3 74.7 16.0 84.0 25.3 75.7 34.5 79.1 42.7 91.5 43.4 91.5 56.6 79.1 57.3 75.7 65.5 84.0 74.7 74.7 84.0 65.5 75.7 57.3 79.1 56.6 91.5 43.4 91.5 42.7 79.1 34.5 75.7 25.3 84.0 16.0 74.7 24.3 65.5 20.9 57.3 8.5 56.6 8.5 43.4 20.9 42.7 24.3 34.5 16.0 25.3 25.3 16.0 34.5 24.3Z"/><circle cx="50" cy="50" r="13"/>',
    /* a pair of dice */
    '<g transform="rotate(-10 30 38)"><rect x="5" y="13" width="48" height="48" rx="10"/><circle cx="17" cy="25" r="4"/><circle cx="29" cy="37" r="4"/><circle cx="41" cy="49" r="4"/></g><g transform="rotate(14 70 66)"><rect x="47" y="43" width="46" height="46" rx="10"/><circle cx="59" cy="55" r="4"/><circle cx="81" cy="55" r="4"/><circle cx="59" cy="77" r="4"/><circle cx="81" cy="77" r="4"/></g>',
    /* Space: a planet on its way round the sun */
    '<circle cx="50" cy="50" r="12"/><path d="M50 29v-7M50 78v-7M29 50h-7M78 50h-7M35 35l-5-5M70 70l-5-5M35 65l-5 5M70 30l-5 5"/><circle cx="50" cy="50" r="43" stroke-dasharray="3 6"/><circle cx="82" cy="21" r="8" fill="rgba(255,255,255,.5)"/>',
    '<path d="M50 10a17 17 0 0 1 11 30h8v9H60c1 14 6 24 15 32H25c9-8 14-18 15-32h-9v-9h8a17 17 0 0 1 11-30ZM19 81h62v11H19Z"/>',
    '<rect x="18" y="44" width="64" height="48" rx="9"/><path d="M31 44V30a19 19 0 0 1 38 0v14" fill="none"/><circle cx="50" cy="63" r="6"/><path d="M50 69v11"/>',
    '<rect x="8" y="8" width="84" height="84" rx="8"/>' + word(50, 68, 50, 'O') + word(23, 29, 17, '8'),
    '<rect x="8" y="8" width="84" height="84" rx="12"/>' + word(48, 70, 58, 'A') + word(80, 85, 16, '1'),
    '<path d="M38 74V18l42-9v55"/><ellipse cx="26" cy="75" rx="13" ry="10"/><ellipse cx="68" cy="65" rx="13" ry="10"/><path d="M38 33l42-9"/>',
    /* the Pong screen saver */
    '<rect x="4" y="16" width="92" height="68" rx="6"/><path d="M50 20v60" stroke-dasharray="5 6"/><rect x="12" y="30" width="5" height="22" rx="2" fill="#fff"/><rect x="83" y="46" width="5" height="22" rx="2" fill="#fff"/><circle cx="66" cy="42" r="4" fill="#fff"/><path d="M58 47l-6 4M46 55l-6 4"/>',
    '<circle cx="50" cy="50" r="42"/><circle cx="50" cy="50" r="33"/>' + word(50, 66, 44, '5'),
    '<path d="M16 86C10 40 36 12 88 12c2 50-26 78-66 68M16 86C32 58 50 42 70 30M34 64l-2-22M34 64l24 2"/>',
    '<path d="M35 66a29 29 0 1 1 30 0v9H35ZM37 83h26M42 91h16M40 48l6 10 8-14 6 10"/>',
    word(50, 66, 42, '7+5'),
    '<path d="M50 8 62 37l31 2-24 20 8 31-27-17-27 17 8-31L7 39l31-2Z"/>'
  ];
  var BRAIN = '<image href="assets/braino-mark.svg" x="4" y="12" width="92" height="76" style="filter:brightness(0) invert(1)"/>';
  /* The keys: the d-pad, and the four round it. */
  var KEYS = [
    '<path d="M37 7h26v30h30v26H63v30H37V63H7V37h30Z"/>',
    '<path d="M50 9 93 88H7Z"/>',
    '<circle cx="50" cy="50" r="43"/><circle cx="50" cy="50" r="22"/>',
    '<rect x="6" y="6" width="88" height="88" rx="20"/>'
  ];
  /* What Braino runs on. */
  var DEVICES = [
    /* a Raspberry Pi Zero */
    '<rect x="3" y="30" width="94" height="42" rx="6"/><path d="M14 36h66" stroke-dasharray="1.5 3.4"/><circle cx="8.5" cy="35.5" r="2"/><circle cx="91.5" cy="35.5" r="2"/><circle cx="8.5" cy="66.5" r="2"/><circle cx="91.5" cy="66.5" r="2"/><rect x="38" y="43" width="16" height="16" rx="1"/><rect x="60" y="44" width="13" height="13" rx="1"/><rect x="3" y="44" width="15" height="14"/><path d="M17 72v5h14v-5M58 72v4h9v-4M74 72v4h9v-4"/>',
    /* an ESP32 board with its touchscreen */
    '<rect x="6" y="18" width="88" height="62" rx="5"/><rect x="17" y="25" width="62" height="48" rx="2"/><rect x="23" y="31" width="14.6" height="17" rx="1.5"/><rect x="39.6" y="31" width="14.6" height="17" rx="1.5"/><rect x="56.2" y="31" width="14.6" height="17" rx="1.5"/><rect x="23" y="50" width="14.6" height="17" rx="1.5"/><rect x="39.6" y="50" width="14.6" height="17" rx="1.5"/><rect x="56.2" y="50" width="14.6" height="17" rx="1.5"/><circle cx="11.5" cy="23.5" r="2"/><circle cx="11.5" cy="74.5" r="2"/><circle cx="88.5" cy="23.5" r="2"/><circle cx="88.5" cy="74.5" r="2"/><path d="M94 43h3v12h-3"/>',
    /* the Anbernic RG40XX V */
    '<path d="M24 4h52a7 7 0 0 1 7 7v66a19 19 0 0 1-19 19H24a7 7 0 0 1-7-7V11a7 7 0 0 1 7-7Z"/><rect x="23" y="10" width="54" height="40" rx="3"/><rect x="28" y="16" width="12.6" height="13" rx="1.5"/><rect x="42.6" y="16" width="12.6" height="13" rx="1.5"/><rect x="57.2" y="16" width="12.6" height="13" rx="1.5"/><rect x="28" y="31" width="12.6" height="13" rx="1.5"/><rect x="42.6" y="31" width="12.6" height="13" rx="1.5"/><rect x="57.2" y="31" width="12.6" height="13" rx="1.5"/><path d="M29 58h5v5h5v5h-5v5h-5v-5h-5v-5h5Z"/><circle cx="66" cy="58" r="2.7"/><circle cx="66" cy="72" r="2.7"/><circle cx="59" cy="65" r="2.7"/><circle cx="73" cy="65" r="2.7"/><circle cx="36" cy="85" r="6"/><path d="M60 82h9M60 86h9M60 90h7"/>',
    /* a tablet */
    '<rect x="4" y="20" width="92" height="60" rx="7"/><rect x="14" y="26" width="70" height="48" rx="2"/><rect x="20" y="32" width="17.3" height="17" rx="1.5"/><rect x="39.3" y="32" width="17.3" height="17" rx="1.5"/><rect x="58.6" y="32" width="17.3" height="17" rx="1.5"/><rect x="20" y="51" width="17.3" height="17" rx="1.5"/><rect x="39.3" y="51" width="17.3" height="17" rx="1.5"/><rect x="58.6" y="51" width="17.3" height="17" rx="1.5"/><circle cx="90" cy="50" r="2.5"/><circle cx="9" cy="50" r="1.2"/>',
    /* a Portal on its stand */
    '<rect x="4" y="18" width="92" height="54" rx="5"/><rect x="9" y="23" width="82" height="44" rx="2"/><rect x="16" y="28" width="21" height="16" rx="1.5"/><rect x="39" y="28" width="21" height="16" rx="1.5"/><rect x="62" y="28" width="21" height="16" rx="1.5"/><rect x="16" y="46" width="21" height="16" rx="1.5"/><rect x="39" y="46" width="21" height="16" rx="1.5"/><rect x="62" y="46" width="21" height="16" rx="1.5"/><path d="M42 72v14M58 72v14M36 86h28v4H36ZM43 18v-6h14v6"/><circle cx="50" cy="15" r="1.3"/>',
    /* the Attaky deck */
    '<rect x="26" y="4" width="48" height="92" rx="4"/><rect x="31" y="9" width="31" height="23" rx="2"/><path d="M67 12v2M67 18v2M67 24v2M67 30v1M26 37h48M26 61h48M33 45h4v4h4v4h-4v4h-4v-4h-4v-4h4Z"/><circle cx="62" cy="45" r="2"/><circle cx="62" cy="54" r="2"/><circle cx="57.5" cy="49.5" r="2"/><circle cx="66.5" cy="49.5" r="2"/><path d="M31 67h38M31 73h38M31 79h38M31 85h38" stroke-dasharray="4 2"/>'
  ];
  var seed = 7;                        /* the same picture on every visit */
  function chance() { seed = (seed * 16807) % 2147483647; return seed / 2147483647; }

  /* Each list in turn, so that no drawing stands beside its own twin. */
  /* A page begins further on in each list than the one before it, so that
     walking through the site shows them all. */
  var page = location.pathname.split('').reduce(function (n, c) { return n + c.charCodeAt(0); }, 0) % 9;
  function next(list) { list.turn = (list.turn === undefined ? page : list.turn) + 1; return list[(list.turn - 1) % list.length]; }

  var room = document.createElement('div');
  room.setAttribute('aria-hidden', 'true');
  room.style.cssText = 'position:fixed;inset:0;z-index:-1;overflow:hidden;pointer-events:none;contain:strict';
  /* On a phone the words fill the width, so what is behind them is fainter. */
  function dim() { room.style.opacity = innerWidth < 760 ? 0.55 : 1; }
  dim();
  addEventListener('resize', dim);
  var lane = 0;
  layers.forEach(function (l) {
    l.box = document.createElement('div');
    l.box.style.cssText = 'position:absolute;inset:0;will-change:transform' + (l.blur ? ';filter:blur(' + l.blur + 'px)' : '');
    l.shapes = [];
    for (var i = 0; i < l.n; i += 1) {
      var from = i % 7 === 3 ? [BRAIN] : i % 7 === 0 ? DEVICES : i % 7 === 5 ? KEYS : LINES;
      var size = l.size[0] + chance() * (l.size[1] - l.size[0]);
      var s = document.createElement('div');
      s.innerHTML = '<svg viewBox="0 0 100 100" width="100%" height="100%" opacity="' + l.alpha * (i % 7 === 3 ? 2.2 : from === DEVICES ? 2.3 : 1.9)
        + '" fill="rgba(255,255,255,.14)" stroke="#fff" stroke-width="' + Math.min(5, 260 / size)
        + '" stroke-linejoin="round" stroke-linecap="round">' + next(from) + '</svg>';
      /* Steps of the golden section share the width out evenly however many
         there are, so that few pass over one another. */
      lane = (lane + 0.618034) % 1;
      s.style.cssText = 'position:absolute;top:0;left:' + (lane * 98 - 3).toFixed(1) + '%;width:' + size + 'px;height:' + size + 'px;will-change:transform';
      l.shapes.push({ el: s, at: (i + chance() * 0.3) / l.n, size: size, turn: chance() * 50 - 25, spin: chance() * 0.03 - 0.015 });
      l.box.appendChild(s);
    }
    room.appendChild(l.box);
  });
  document.body.insertBefore(room, document.body.firstChild);

  var px = 0, py = 0, waiting = false;
  function place() {
    waiting = false;
    var y = still.matches ? 0 : scrollY, tall = innerHeight;
    layers.forEach(function (l) {
      l.box.style.transform = 'translate3d(' + -px * l.sway + 'px,' + -py * l.sway + 'px,0)';
      l.shapes.forEach(function (s) {
        /* Out at the top, in again at the bottom: a few shapes do for a page
           of any length. */
        var round = tall + 2 * s.size;
        var at = ((s.at * round - y * l.speed) % round + round) % round - s.size;
        s.el.style.transform = 'translate3d(0,' + at.toFixed(1) + 'px,0) rotate(' + (s.turn + y * s.spin).toFixed(2) + 'deg)';
      });
    });
  }
  function soon() { if (!waiting) { waiting = true; requestAnimationFrame(place); } }
  addEventListener('scroll', soon, { passive: true });
  addEventListener('resize', soon);
  if (matchMedia('(hover: hover)').matches) {
    addEventListener('pointermove', function (e) {
      if (still.matches) { return; }
      px = e.clientX / innerWidth - 0.5; py = e.clientY / innerHeight - 0.5; soon();
    }, { passive: true });
  }
  place();
})();
