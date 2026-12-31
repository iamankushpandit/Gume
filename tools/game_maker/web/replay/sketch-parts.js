// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The sketch's other kinds of game: a quiz, a story, cards, sorting, a map and
 * a beat. Each is begin(s), which sets s.b up, and draw(s), which lays its
 * buttons; a button's `does` is what a press on it does. Simple on purpose:
 * the engine's own file takes the sketch's place as soon as it can be made. */

const mixed = (s, list) => {
  const out = [...list];
  for (let i = out.length - 1; i > 0; i--) { const j = Math.floor(s.random() * (i + 1)); [out[i], out[j]] = [out[j], out[i]]; }
  return out;
};
/* Words over as many lines as they need, in the middle; returns where they end. */
function lines(s, words, y, size, most, x = s.w / 2) {
  const c = s.c, rows = [""];
  c.font = `600 ${size}px system-ui, "Segoe UI", sans-serif`;
  for (const w of words.split(" ")) {
    const next = rows.at(-1) ? rows.at(-1) + " " + w : w;
    if (rows.at(-1) && c.measureText(next).width > most) rows.push(w); else rows[rows.length - 1] = next;
  }
  rows.forEach((r, i) => s.text(r, x, y + i * size * 1.25, size, s.ink, "center", 600, most));
  return y + rows.length * size * 1.25;
}
const lose = s => { s.flash = .4; if (s.game.numbers.lives && --s.lives <= 0) { s.over(false); return true; } return false; };
const later = (s, page) => { const at = s.first(page); at >= 0 ? s.go(at) : s.next(); };

/* A wall, as the engine draws one: bricks to the edge, so that walls side by
 * side are one wall and none looks like a button. */
function bricks(c, x, y, side) {
  c.fillStyle = "#5a628f"; c.fillRect(x, y, side + .5, side + .5);
  c.fillStyle = "#3b4270";
  const row = side / 3, t = Math.max(1, side / 24);
  for (let r = 0; r < 3; r++) { c.fillRect(x, y + r * row, side, t); c.fillRect(x + (r % 2 ? 0 : side / 2), y + r * row, t, row); }
}

export const PARTS = {
  choose: {
    begin(s) { const it = s.item = s.game.choose.items[s.n % s.game.choose.items.length]; s.b = {answers: mixed(s, [it.answer, ...it.wrong])}; },
    draw(s) {
      const u = s.u, it = s.item, two = Math.ceil(s.b.answers.length / 2), w = (s.w - 30 * u) / 2, top = s.h - two * 40 * u - 4 * u, had = it.picture && s.picture(it.picture, s.w / 2 - 30 * u, 26 * u, 60 * u);
      if (it.count && it.picture) s.text("× " + it.count, s.w / 2 + 44 * u, 58 * u, 18 * u, s.ink);
      lines(s, it.ask, had ? 98 * u : 60 * u, 16 * u, s.w - 24 * u);
      s.b.answers.forEach((a, i) => s.button(a, 10 * u + (i % 2) * (w + 10 * u), top + Math.floor(i / 2) * 40 * u, w, 34 * u, {does: () => {
        if (a === it.answer) { s.points++; later(s, "right"); } else if (!lose(s)) later(s, "wrong");
      }}, true));
    },
  },
  story: {
    begin(s) { s.b = {at: 0}; },
    draw(s) {
      const u = s.u, all = s.game.story.scenes, scene = all[s.b.at] || all[0], ways = scene.choices || [];
      const had = scene.picture && s.picture(scene.picture, s.w / 2 - 32 * u, 14 * u, 64 * u);
      lines(s, scene.text, had ? 92 * u : 40 * u, 15 * u, s.w - 24 * u);
      const to = ways.length ? ways.map(c => [c.say, () => { s.b.at = Math.max(0, all.findIndex(x => x.n === c.to)); }]) : [["The end", () => s.over(true)]];
      to.forEach(([label, does], i) => s.button(label, s.w / 2 - 120 * u, s.h - (to.length - i) * 36 * u - 4 * u, 240 * u, 31 * u, {does}));
    },
  },
  cards: {
    begin(s) {
      const pairs = s.game.cards.pairs.slice(0, 6);
      s.b = {cards: mixed(s, pairs.flatMap((p, k) => [{k, word: p.a, picture: p.a_picture}, {k, word: p.b, picture: p.b_picture || (p.b === p.a ? p.a_picture : "")}])), up: []};
      if (s.o.still || s.o.demo) { const first = s.b.cards[0]; [first, s.b.cards.find(c => c !== first && c.k === first.k)].forEach(c => { c.done = true; }); }
    },
    draw(s) {
      const u = s.u, b = s.b, n = b.cards.length, cols = s.w > s.h ? Math.ceil(n / Math.max(2, Math.floor(n / 4))) : Math.min(3, n), rows = Math.ceil(n / cols), top = 28 * u;
      const w = (s.w - 8 * u) / cols, h = (s.h - top - 4 * u) / rows;
      b.cards.forEach((card, i) => {
        const x = 6 * u + (i % cols) * w, y = top + Math.floor(i / cols) * h, open = card.done || b.up.includes(card);
        s.button(open && !card.picture ? card.word : "", x, y, w - 4 * u, h - 4 * u, {does: () => {
          if (open) return;
          if (b.up.length > 1) b.up = [];
          b.up.push(card);
          if (b.up.length < 2) return;
          if (b.up[0].k !== b.up[1].k) return;
          b.up.forEach(c => { c.done = true; }); b.up = []; s.points++;
          if (b.cards.every(c => c.done)) s.over(true);
        }}, true);
        const size = Math.min(w, h) * .7;
        if (open && card.picture) s.picture(card.picture, x + (w - 4 * u - size) / 2, y + (h - 4 * u - size) / 2, size);
      });
    },
  },
  sort: {
    begin(s) { s.item = s.game.sort.items[s.n % s.game.sort.items.length]; },
    draw(s) {
      const u = s.u, bins = s.game.sort.bins, it = s.item, w = (s.w - 8 * u) / bins.length;
      const had = it.picture && s.picture(it.picture, s.w / 2 - 34 * u, 30 * u, 68 * u);
      s.text(it.thing, s.w / 2, had ? 110 * u : 70 * u, 17 * u, s.ink);
      bins.forEach((bin, i) => {
        const x = 6 * u + i * w, y = s.h - 78 * u, pic = bin.picture;
        s.button(pic ? "" : bin.name, x, y, w - 4 * u, 72 * u, {does: () => { if (it.bin === i) { s.points++; s.next(); } else lose(s); }}, true);
        if (pic) { s.picture(pic, x + (w - 4 * u) / 2 - 18 * u, y + 6 * u, 36 * u); s.text(bin.name, x + (w - 4 * u) / 2, y + 57 * u, 12 * u, "#fff", "center", 600, w - 12 * u); }
      });
    },
  },
  board: {
    begin(s) {
      const rows = s.game.board.rows.map(r => [...r]), kind = ch => s.game.board.legend[ch]?.is;
      s.b = {rows, kind, x: 0, y: 0};
      rows.forEach((r, y) => r.forEach((ch, x) => { if (kind(ch) === "player") { Object.assign(s.b, {x, y, who: ch}); r[x] = "."; } }));
    },
    draw(s) {
      const u = s.u, b = s.b, cols = Math.max(...b.rows.map(r => r.length)), top = 28 * u, side = Math.min((s.w - 8 * u) / cols, (s.h - top - 4 * u) / b.rows.length), left = (s.w - side * cols) / 2;
      const put = (ch, x, y) => { const d = s.game.board.legend[ch]; if (d && !s.picture(d.picture, left + x * side + side * .1, top + y * side + side * .1, side * .8)) s.text(d.name, left + (x + .5) * side, top + (y + .5) * side, 9 * u, s.ink, "center", 600, side); };
      b.rows.forEach((r, y) => r.forEach((ch, x) => {
        if (ch === "#") bricks(s.c, left + x * side, top + y * side, side);
        else { s.c.fillStyle = "#232a5c"; s.c.fillRect(left + x * side + 1, top + y * side + 1, side - 2, side - 2); }
        if (ch !== "#") put(ch, x, y);
        // A press beside the player is a step there.
        if (ch !== "#" && Math.abs(x - b.x) + Math.abs(y - b.y) === 1) s.buttons.push({x: left + x * side, y: top + y * side, w: side, h: side, label: "", goes: {does: () => {
          const what = b.kind(ch);
          b.x = x; b.y = y;
          if (what === "point") { s.points++; r[x] = "."; }
          if (what === "goal") s.over(true);
          if (what === "danger") lose(s);
        }}});
      }));
      put(b.who, b.x, b.y);
    },
  },
  beat: {
    begin(s) { s.b = {from: s.t}; },
    draw(s) {
      const u = s.u, beat = s.game.beat, all = [...beat.pattern], step = 15 / beat.tempo, w = (s.w - 20 * u) / all.length, now = s.o.still ? 4 : (s.t - s.b.from) / step, at = Math.floor(now) % all.length;
      all.forEach((ch, i) => {
        s.c.fillStyle = i === at ? "#ffffff" : ch === "x" ? s.accent : "#2b3170";
        s.c.beginPath(); s.c.roundRect(10 * u + i * w + 1, s.h * .3, w - 2, 34 * u, 3 * u); s.c.fill();
      });
      s.button("Tap", s.w / 2 - 60 * u, s.h - 74 * u, 120 * u, 62 * u, {does: () => {
        if (all[at] !== "x") return void lose(s);
        s.points++;
        const goal = s.game.numbers.goal;
        if (goal && s.points >= goal) s.over(true);
      }});
    },
  },
};
