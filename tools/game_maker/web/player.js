// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The real game, played in the page: the same game.wasm a card gets, run by the
 * browser, with every call of wasm/braino.h answered the way a console answers.
 *
 * What a console has and a page has not is said as such: no other console is
 * nearby, no file is on a card, and what a game keeps is gone with the page. */

const DOTS = 2, FRAME_MS = 20;          // the canvas has two dots for one of the console's, for sharper words
const css = c => { const r = c >> 11 & 31, g = c >> 5 & 63, b = c & 31; return `rgb(${r * 255 / 31 | 0},${g * 255 / 63 | 0},${b * 255 / 31 | 0})`; };

/* Font 2's own spacing, so that every line breaks where a console breaks it:
 * TFT_eSPI's widths from the space on, two letters a byte, the first in the low half. */
const WIDE = [0x36, 0x94, 0x98, 0x39, 0x77, 0x68, 0x63, 0x75, 0x88, 0x88, 0x88, 0x88, 0x88, 0x33, 0x66, 0x86,
              0x89, 0x88, 0x88, 0x88, 0x48, 0x88, 0xA7, 0x88, 0x88, 0x88, 0x88, 0xA8, 0x88, 0x48, 0x47, 0x97,
              0x74, 0x77, 0x77, 0x76, 0x47, 0x65, 0x84, 0x87, 0x87, 0x66, 0x75, 0x88, 0x76, 0x57, 0x53, 0x68];
const wide = (font, c) => font === 1 ? 6 : c < 32 || c > 127 ? 6 : WIDE[c - 32 >> 1] >> (c & 1) * 4 & 15;

export class Player {
  /* options: still (one picture, no play; a number is how many frames of play
   * go by before it is taken), skip (press Start by itself), demo
   * (it plays itself), ring (an element laid over what the keys are on). */
  constructor(canvas, module, game, w, h, options = {}) {
    Object.assign(this, {canvas, game, w, h, o: options, finger: {down: false, x: w / 2, y: h * .8}, told: null, held: 0, stops: [], words: [], kept: new Map(), best: 0, n: 0, ahead: 0});
    canvas.width = w * DOTS; canvas.height = h * DOTS;
    this.c = canvas.getContext("2d", {alpha: false});
    this.c.setTransform(DOTS, 0, 0, DOTS, 0, 0); this.c.imageSmoothingEnabled = false;
    this.c.textBaseline = "alphabetic"; this.c.textAlign = "center";
    this.began = performance.now();
    const calls = this.calls();
    const wants = Object.fromEntries(WebAssembly.Module.imports(module).map(i => [i.name, calls[i.name] || (() => 0)]));
    this.x = new WebAssembly.Instance(module, {braino: wants}).exports;
    this.x._initialize?.(); this.x.init?.();
    this.frame();
    if (options.still) {                // a page is drawn in its second frame; the clock runs ahead for the rest
      for (let i = 0, most = Math.max(+options.still, 3); i < most && !this.closed; i++) { this.ahead += FRAME_MS; this.frame(); }
      this.closed = true; return;
    }
    let last = 0;
    const step = now => {
      if (this.closed) return;
      this.raf = requestAnimationFrame(step);
      if (now - last < FRAME_MS - 2) return;
      last = now;
      if (options.demo) this.demo();
      this.frame();
    };
    this.raf = requestAnimationFrame(step);
  }
  frame() {
    try { this.x.frame(this.now()); } catch (e) { this.closed = true; console.error("the game stopped", e); return; }
    const go = this.o.skip && this.n < 3 && this.stops[this.o.skip === true ? 0 : this.o.skip - 1];
    if (go && ++this.n === 3) this.press(go);
  }
  now() { return performance.now() - this.began + this.ahead | 0; }
  close() { this.closed = true; cancelAnimationFrame(this.raf); this.mark(null); }
  fit() { this.mark(this.on); }

  /* ---- what a game may call ---- */
  calls() {
    const c = this.c, mem = () => this.x.memory.buffer;
    const rect = (x, y, w, h, colour) => {
      if (w <= 0 || h <= 0) return;
      c.fillStyle = css(colour); c.fillRect(x, y, w, h); this.covers(x, y, w, h);
    };
    const image = (x, y, w, h, at, key) => {
      if (w <= 0 || h <= 0 || w * h > 1 << 20) return;
      const from = new Uint16Array(mem().slice(at, at + w * h * 2)), px = new ImageData(w, h), to = px.data;
      from.forEach((v, i) => { if (v === key) return; to[i * 4] = (v >> 11) * 255 / 31; to[i * 4 + 1] = (v >> 5 & 63) * 255 / 63; to[i * 4 + 2] = (v & 31) * 255 / 31; to[i * 4 + 3] = 255; });
      const s = this.scrap ||= document.createElement("canvas");
      s.width = w; s.height = h; s.getContext("2d").putImageData(px, 0, 0); c.drawImage(s, x, y);
    };
    return {
      screen_w: () => this.w, screen_h: () => this.h, millis: () => this.now(),
      fill_rect: rect,
      fill_rects: (at, n) => {
        const v = new DataView(mem(), at, n * 12);
        for (let i = 0; i < n; i++) rect(v.getInt16(i * 12, true), v.getInt16(i * 12 + 2, true), v.getInt16(i * 12 + 4, true), v.getInt16(i * 12 + 6, true), v.getUint16(i * 12 + 8, true));
      },
      button: (x, y, w, h, fill, edge) => {
        rect(x, y, w, h, edge); rect(x + 1, y + 1, w - 2, h - 2, fill);
        this.stops.push({x, y, w, h});
      },
      line: (x0, y0, x1, y1, colour) => {
        c.fillStyle = css(colour);
        const dx = Math.abs(x1 - x0), dy = -Math.abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
        for (let e = dx + dy, i = 0; i < 4000; i++) {
          c.fillRect(x0, y0, 1, 1);
          if (x0 === x1 && y0 === y1) return;
          const twice = 2 * e;
          if (twice >= dy) { e += dy; x0 += sx; }
          if (twice <= dx) { e += dx; y0 += sy; }
        }
      },
      fill_circle: (x, y, r, colour) => { if (r < 0) return; c.fillStyle = css(colour); c.beginPath(); c.arc(x + .5, y + .5, r + .5, 0, 7); c.fill(); },
      blit: (x, y, w, h, at) => image(x, y, w, h, at, -1),
      sprite: (x, y, w, h, at, key) => image(x, y, w, h, at, key & 0xffff),
      text: (x, y, at, len, font, fg, bg) => this.text(x, y, String.fromCharCode(...new Uint8Array(mem(), at, Math.max(0, Math.min(len, 200)))), font === 1 ? 1 : 2, fg, bg),
      touch: at => {
        // A press shorter than a frame is still a press: it is held for two reads.
        const f = this.finger, down = f.down || this.held > 0;
        if (this.held) this.held--;
        new Int32Array(mem(), at, 3).set([+down, f.x | 0, f.y | 0]);
        return +down;
      },
      keys: () => 0, log: () => 0, mark: () => 0,
      file_read: () => -1,
      store_load: (slot, at, len) => this.load(slot, at, len), store_save: (slot, at, len) => { this.kept.set(slot, mem().slice(at, at + len)); },
      console_load: (at, len) => this.load("console", at, len), console_save: (at, len) => { this.kept.set("console", mem().slice(at, at + len)); }, console_clear: () => { this.kept.delete("console"); },
      score_get: () => this.best, score_best: (v, low) => { const better = !this.best || (low ? v < this.best : v > this.best); if (better) this.best = v; return +better; },
      sound: cue => this.o.sound?.(cue), light: () => 0,
      random: below => below > 0 ? Math.random() * below | 0 : 0,
      battery_low: () => 0, go_home: () => { this.home = true; }
    };
  }
  load(slot, at, len) {
    const has = this.kept.get(slot);
    if (has?.byteLength !== len) return 0;
    new Uint8Array(this.x.memory.buffer, at, len).set(new Uint8Array(has));
    return len;
  }
  text(x, y, s, font, fg, bg) {
    const c = this.c, tall = font === 1 ? 8 : 16, all = [...s].reduce((n, ch) => n + wide(font, ch.charCodeAt(0)), 0);
    if (bg >= 0) { c.fillStyle = css(bg); c.fillRect(x, y, all, tall); this.covers(x, y, all, tall); }
    c.fillStyle = css(fg);
    c.font = font === 1 ? "600 8px ui-monospace,Consolas,monospace" : "600 13.5px 'Arial Narrow',Arial,'Liberation Sans',sans-serif";
    let at = x;
    for (const ch of s) {
      const w = wide(font, ch.charCodeAt(0));
      if (ch !== " ") c.fillText(ch, at + (w - 1) / 2, y + (font === 1 ? 7 : 12.5), Math.max(2, w - .5));
      at += w;
    }
    if (s) this.words.push({x, y, w: all, h: tall, s});
  }
  /* What is painted over is there no more, to be pressed or read. */
  covers(x, y, w, h) {
    const under = r => x <= r.x + r.w / 2 && x + w >= r.x + r.w / 2 && y <= r.y + r.h / 2 && y + h >= r.y + r.h / 2 && w * h * 2 >= r.w * r.h;
    if (this.words.length) this.words = this.words.filter(r => !under(r));
    if (this.stops.length) this.stops = this.stops.filter(r => !under(r));
  }

  /* ---- a finger, a mouse ---- */
  down(x, y) { Object.assign(this.finger, {down: true, x, y}); this.held = 2; this.mark(null); }
  drag(x, y) { Object.assign(this.finger, {x, y}); }
  up() { this.finger.down = false; }
  press(b) { if (b) { this.down(b.x + b.w / 2, b.y + b.h / 2); this.up(); this.held = 3; } }

  /* ---- keys: a ring goes from button to button, as on a console ---- */
  keys(key, down) {
    const way = {ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1]}[key], all = this.stops;
    if (!all.length) return false;
    const pads = this.game.move?.steer === "side to side" && all.length < 4 && all.every(b => b.y === all[0].y) && all.length > 1;
    const hold = b => { if (down) { this.down(b.x + b.w / 2, b.y + b.h / 2); this.mark(b); } else this.up(); };
    if (pads && way?.[0]) { hold(way[0] < 0 ? all[0] : all.at(-1)); return true; }
    if (pads && all.length === 3) { hold(all[1]); return true; }
    if (!way) { hold(this.standing() || all[0]); return true; }
    if (!down) return true;
    const from = this.standing();
    if (!from) { this.mark(all[0]); return true; }
    const mid = b => [b.x + b.w / 2, b.y + b.h / 2], [fx, fy] = mid(from);
    const far = b => { const [x, y] = mid(b), on = (x - fx) * way[0] + (y - fy) * way[1], off = Math.abs((x - fx) * way[1]) + Math.abs((y - fy) * way[0]); return on > 2 ? on + off * 2 : Infinity; };
    const to = all.filter(b => b !== from).sort((a, b) => far(a) - far(b))[0];
    if (to && far(to) < Infinity) this.mark(to);
    return true;
  }
  standing() { return this.on && this.stops.find(b => b.x === this.on.x && b.y === this.on.y && b.w === this.on.w); }
  mark(b) {
    this.on = b;
    const el = this.o.ring;
    if (!el) return;
    el.hidden = !b;
    if (b) Object.assign(el.style, {left: b.x / this.w * 100 + "%", top: b.y / this.h * 100 + "%", width: b.w / this.w * 100 + "%", height: b.h / this.h * 100 + "%"});
  }

  /* ---- a game that shows itself, beside a question ---- */
  demo() {
    const t = this.now() / 1000, steer = this.game.move?.steer, all = this.stops;
    if (steer === "side to side") { const b = all[Math.sin(t * 1.9) < 0 ? 0 : all.length - 1]; if (b) this.down(b.x + b.w / 2, b.y + b.h / 2); }
    else if (steer === "follow finger") this.down(this.w * (.5 + .34 * Math.sin(t * 1.7)), this.h * (.52 + .2 * Math.sin(t * 2.6)));
    else if (steer === "tap to rise" || steer === "tap to jump") Math.sin(t * 5) > .4 ? this.down(this.w / 2, this.h / 2) : this.up();
  }

  /* What stands on the screen, line by line, for somebody who cannot see it. */
  said() {
    const rows = new Map();
    for (const w of this.words) rows.set(w.y, [...(rows.get(w.y) || []), w]);
    return [...rows].sort((a, b) => a[0] - b[0]).map(([, all]) => all.sort((a, b) => a.x - b.x)
      .reduce((s, w, i) => s + (i && w.x - all[i - 1].x - all[i - 1].w > 2 ? " " : "") + w.s, "").trim()).filter(Boolean);
  }
}

const made = new WeakMap();
/* A game's program, compiled: from a version of it, a pick's, or one page of
 * it as a still picture. null when the server has none for it. */
export async function program(game, url) {
  if (!made.has(game)) made.set(game, new Map());
  const all = made.get(game);
  if (!all.has(url)) all.set(url, fetch(url).then(r => r.ok ? r.arrayBuffer() : null).then(b => b && WebAssembly.compile(b)).catch(() => null));
  return all.get(url);
}
