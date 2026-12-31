// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A console in a page: runs a game from a card and draws what it draws.
 *
 * This is the game maker's own player, not the console's program. It gives a
 * game the calls of wasm/braino.h, draws them pixel by pixel the way the
 * console's driver does, in the console's own two fonts, and holds the game to
 * the console's rules about them. It runs in a worker of the page
 * (player-worker.js) and in Node (try-game.js), so a game can be opened and
 * pressed on a computer that has no PC build of Braino!.
 *
 * What it cannot show is in the maker's README, "The maker's own player".
 *
 * It also holds a game to what a console gives it: its own memory and no more
 * (memory.js), and so long for each call.
 *
 * It is a plain script, not a module, so that a worker, Node and a page opened
 * from a file can all load it: everything is in one global, BrainoConsole. */
"use strict";
(function (root) {

const {fence} = typeof require === "function" ? require("./memory.js") : root.BrainoMemory;

const LIMIT = 32767;              // WasmClip::sane()
const IMAGE_SIDE = 4096;
const CALL_MS = 3000;             // WasmGuard.h, LIMIT_MS; player.py gives its tries less
const SLOTS = 4, MOST_KEPT = 512; // WasmPlay.cpp, BLOB_SLOTS and BLOB_MAX
const BAR = 30;                   // TOP_BAR_HEIGHT, include/BoardConfig.h

class GameStopped extends Error {
  /* kind: "memory", "trap", "range", "home", "deep", "slow" */
  constructor(kind, words) { super(words); this.kind = kind; }
}

const sane = (...v) => v.every(n => n >= -LIMIT - 1 && n <= LIMIT);

/* The game's own area of a panel, in 16-bit colour, and what is on it that a
 * selector could stop at. */
class Area {
  constructor(w, h, fonts) {
    this.w = w; this.h = h; this.fonts = fonts;
    this.px = new Uint16Array(w * h);
    this.stops = [];              // what braino_button drew and nothing has covered since
    this.words = [];              // what braino_text wrote, likewise
    this.painted = 0;             // counts drawing calls that reached the area
    this.cut = [];                // the buttons and the words that ran past its edge
  }
  clear() { this.px.fill(0); this.stops = []; this.words = []; }

  rect(x, y, w, h, c) {
    if (w <= 0 || h <= 0) return;
    const x0 = Math.max(0, x), y0 = Math.max(0, y);
    const x1 = Math.min(this.w, x + w), y1 = Math.min(this.h, y + h);
    if (x0 >= x1 || y0 >= y1) return;
    for (let r = y0; r < y1; r++) this.px.fill(c, r * this.w + x0, r * this.w + x1);
    this.painted++;
  }
  /* A plain fill over a button's middle, or over a word, takes it away. */
  cover(x, y, w, h) {
    const over = (mx, my) => mx >= x && mx < x + w && my >= y && my < y + h;
    this.stops = this.stops.filter(s => !over(s.x + (s.w >> 1), s.y + (s.h >> 1)));
    this.words = this.words.filter(s => !over(s.x + (s.w >> 1), s.y + (s.h >> 1)));
  }
  _past(x, y, w, h, what) {
    if (x >= 0 && y >= 0 && x + w <= this.w && y + h <= this.h) return false;
    if (this.cut.length < 20 && !this.cut.includes(what)) this.cut.push(what);
    return true;
  }
  /* What is written on a stop, which is how a person names it. */
  labelOf(s) {
    const on = this.words.filter(o => {
      const x = o.x + o.w / 2, y = o.y + o.h / 2;
      return x >= s.x && x < s.x + s.w && y >= s.y && y < s.y + s.h;
    });
    return on.map(o => o.s.trim()).join(" ");
  }
  dot(x, y, c) {
    if (x >= 0 && y >= 0 && x < this.w && y < this.h) this.px[y * this.w + x] = c;
  }
  button(x, y, w, h, fill, edge) {
    if (w <= 0 || h <= 0) return;
    this.cover(x, y, w, h);
    this.rect(x, y, w, h, fill);
    if (this._past(x, y, w, h, "a button")) return;     // a clipped control is no stop
    this.rect(x, y, w, 1, edge); this.rect(x, y + h - 1, w, 1, edge);
    this.rect(x, y, 1, h, edge); this.rect(x + w - 1, y, 1, h, edge);
    this.stops.push({x, y, w, h, fill, edge});
  }
  line(x0, y0, x1, y1, c) {
    const dx = Math.abs(x1 - x0), dy = -Math.abs(y1 - y0);
    const sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    let err = dx + dy, left = dx - dy + 2;
    while (left-- > 0) {
      this.dot(x0, y0, c);
      if (x0 === x1 && y0 === y1) break;
      const e = 2 * err;
      if (e >= dy) { err += dy; x0 += sx; }
      if (e <= dx) { err += dx; y0 += sy; }
    }
    this.painted++;
  }
  circle(cx, cy, r, c) {
    if (r < 0) return;
    const from = Math.max(0, cy - r), to = Math.min(this.h - 1, cy + r);
    for (let y = from; y <= to; y++) {
      const half = Math.floor(Math.sqrt(r * r + r - (y - cy) * (y - cy)));
      const a = Math.max(0, cx - half), b = Math.min(this.w - 1, cx + half);
      if (a <= b) this.px.fill(c, y * this.w + a, y * this.w + b + 1);
    }
    this.painted++;
  }
  image(x, y, w, h, src, key) {
    for (let r = Math.max(0, -y); r < h && y + r < this.h; r++)
      for (let i = Math.max(0, -x); i < w && x + i < this.w; i++) {
        const c = src(r * w + i);
        if (c !== key) this.px[(y + r) * this.w + x + i] = c;
      }
    this.painted++;
  }
  textWidth(s, font) {
    if (font === 1 || !this.fonts) return s.length * (font === 1 ? 6 : 8);
    let w = 0;
    for (const ch of s) w += this.fonts.f2w[ch.charCodeAt(0) - 32] || 0;
    return w;
  }
  text(x, y, s, font, fg, bg) {
    const width = this.textWidth(s, font), tall = font === 1 ? 8 : 16;
    if (s.trim()) {
      this._past(x, y, width - 1, tall - 1, 'the words "' + s.trim() + '"');
      this.words = this.words.filter(o => !(o.x === x && o.y === y));
      this.words.push({x, y, w: width, h: tall, s});
    }
    if (bg >= 0) for (let r = 0; r < tall; r++) for (let i = 0; i < width; i++) this.dot(x + i, y + r, bg);
    this.painted++;
    if (!this.fonts) {            // no fonts on this computer yet: a bar a word long
      for (let r = tall >> 2; r < tall * 3 >> 2; r++) for (let i = 0; i < width - 2; i++) this.dot(x + i, y + r, fg);
      return;
    }
    for (const ch of s) {
      const n = ch.charCodeAt(0);
      if (font === 1) {
        for (let col = 0; col < 5; col++) {
          const bits = this.fonts.f1[n * 5 + col] || 0;
          for (let r = 0; r < 8; r++) if (bits >> r & 1) this.dot(x + col, y + r, fg);
        }
        x += 6;
      } else {
        const w = this.fonts.f2w[n - 32] || 0, rows = this.fonts.f2[n - 32] || [];
        const bytes = (w + 6) >> 3;
        for (let r = 0; r < 16; r++) for (let i = 0; i < w; i++)
          if ((rows[r * bytes + (i >> 3)] || 0) >> (7 - (i & 7)) & 1) this.dot(x + i, y + r, fg);
        x += w;
      }
    }
  }
  /* The picture as a page's canvas takes it. */
  rgba(out) {
    out = out || new Uint8ClampedArray(this.px.length * 4);
    for (let i = 0, o = 0; i < this.px.length; i++, o += 4) {
      const c = this.px[i];
      out[o] = (c >> 11) * 255 / 31; out[o + 1] = (c >> 5 & 63) * 255 / 63;
      out[o + 2] = (c & 31) * 255 / 31; out[o + 3] = 255;
    }
    return out;
  }
}

/* One game, open. `keep` is where its scores and slots live between visits: a
 * plain object, saved by whoever owns it. */
class Game {
  constructor(area, options) {
    const o = options || {};
    this.area = area;
    this.keep = o.keep || {slots: {}, best: null};
    this.onSound = o.onSound || (() => {});
    this.onLog = o.onLog || (() => {});
    this.random = o.random || Math.random;
    this.touch = {down: 0, x: 0, y: 0};
    this.now = 0;
    this.sounds = 0;
    this.left = false;            // the game asked for the launcher
    this.lost = false;            // it saved something a console does not keep
    this.clock = o.clock || (() => performance.now());
    this.callMs = o.callMs || CALL_MS;
  }
  open(bytes) {
    let module = new WebAssembly.Module(bytes), held;     // it throws where this is no game at all
    try { held = fence(bytes); }
    catch (e) { throw new GameStopped("range", "No console would run this game: " + e.message + "."); }
    module = new WebAssembly.Module(held.bytes);
    this.memory = held.limit;
    const calls = this._calls();
    for (const i of WebAssembly.Module.imports(module))
      if (i.module !== "braino" || !(i.name in calls))
        throw new GameStopped("range", "The game calls " + i.name + "(), which no console has.");
    this.exports = new WebAssembly.Instance(module, {braino: calls}).exports;
    this._call("init");
  }
  frame(now) {
    this.now = now;
    this._call("frame", now);
    if (this.left) throw new GameStopped("home", "The game went back to the home screen.");
  }
  /* What a console does after its screen saver or sleep. */
  wake() {
    this.area.clear();
    if (this.exports.redraw) this._call("redraw");
  }
  _call(name, arg) {
    const from = this.clock();
    try { this.exports[name](arg | 0); }
    catch (e) {
      if (e instanceof GameStopped) throw e;
      const said = String(e && e.message || e);
      if (/stack|recursion/i.test(said))
        throw new GameStopped("deep", "The game's functions call each other too deep.");
      if (/out of bounds|bounds/i.test(said))
        throw new GameStopped("memory", "The game reached past the end of its own memory.");
      if (/divide by zero|remainder by zero/i.test(said))
        throw new GameStopped("trap", "The game divided by zero.");
      throw new GameStopped("trap", "The game stopped by itself: " + said + ".");
    }
    const took = this.clock() - from;
    if (took > this.callMs)
      throw new GameStopped("slow", "The game thought for " + (took / 1000).toFixed(1) + " seconds at once. A console " +
        "is slower than this computer, and ends a game that keeps it waiting for " + CALL_MS / 1000 + ".");
  }
  _mem(at, len) {
    const buf = this.exports.memory ? this.exports.memory.buffer : new ArrayBuffer(0);
    at >>>= 0;
    if (len < 0 || at + len > Math.min(this.memory, buf.byteLength))
      throw new GameStopped("memory", "The game gave the console a place outside its own memory.");
    return new DataView(buf, at, len);
  }
  _text(at, len, most) {
    const v = this._mem(at, len);
    let s = "";
    for (let i = 0; i < Math.min(len, most); i++) {
      const c = v.getUint8(i);
      if (!c) break;
      s += c >= 32 && c < 127 ? String.fromCharCode(c) : "";
    }
    return s;
  }
  _calls() {
    const a = this.area, me = this;
    const copy = v => Array.from(new Uint8Array(v.buffer, v.byteOffset, v.byteLength));
    // As WasmPlay.cpp has it: what was saved, zeroes where there is less, and
    // always the length that was asked for. A size or a place no console has
    // is nothing loaded and nothing saved.
    const fits = (slot, len) => slot >= 0 && slot < SLOTS && len > 0 && len <= MOST_KEPT;
    const load = (saved, dst, len) => {
      const v = me._mem(dst, len);
      for (let i = 0; i < len; i++) v.setUint8(i, saved && i < saved.length ? saved[i] : 0);
      return len;
    };
    const image = (x, y, w, h, at, key) => {
      if (!sane(x, y) || w <= 0 || h <= 0 || w > IMAGE_SIDE || h > IMAGE_SIDE) return;
      const v = me._mem(at, w * h * 2);
      a.image(x, y, w, h, i => v.getUint16(i * 2, true), key);
    };
    const c16 = c => c & 0xFFFF;
    return {
      screen_w: () => a.w, screen_h: () => a.h, millis: () => me.now | 0,
      fill_rect(x, y, w, h, c) { if (sane(x, y, w, h)) { a.cover(x, y, w, h); a.rect(x, y, w, h, c16(c)); } },
      fill_rects(at, n) {
        if (n < 0 || n > 4096) throw new GameStopped("range", "The game asked for too many boxes at once.");
        const v = me._mem(at, n * 12);
        let room = 4 * a.w * a.h;
        for (let i = 0; i < n; i++) {
          const g = k => v.getInt16(i * 12 + k, true), w = g(4), h = g(6);
          if (w > 0 && h > 0 && (room -= Math.min(w, a.w) * Math.min(h, a.h)) < 0) break;
          a.rect(g(0), g(2), w, h, v.getUint16(i * 12 + 8, true));
        }
      },
      button(x, y, w, h, f, e) { if (sane(x, y, w, h)) a.button(x, y, w, h, c16(f), c16(e)); },
      line(x0, y0, x1, y1, c) { if (sane(x0, y0, x1, y1)) a.line(x0, y0, x1, y1, c16(c)); },
      fill_circle(x, y, r, c) { if (sane(x, y, r)) a.circle(x, y, r, c16(c)); },
      blit(x, y, w, h, at) { image(x, y, w, h, at, -1); },
      sprite(x, y, w, h, at, key) { image(x, y, w, h, at, c16(key)); },
      text(x, y, at, len, font, fg, bg) {
        if (len < 0 || !sane(x, y)) return;
        const s = me._text(at, len, 63);
        a.text(x, y, s, font === 1 ? 1 : 2, c16(fg), bg < 0 ? -1 : c16(bg));
      },
      touch(at) {
        const v = me._mem(at, 12);
        v.setInt32(0, me.touch.down, true); v.setInt32(4, me.touch.x, true); v.setInt32(8, me.touch.y, true);
        return me.touch.down;
      },
      keys: () => 0,
      log(at, len) { if (len >= 0) me.onLog(me._text(at, len, 64)); },
      mark() {},
      // A game's data files are not here: what a small board says of them too.
      file_read: () => -1,
      store_load: (slot, dst, len) => fits(slot, len) ? load(me.keep.slots[slot], dst, len) : 0,
      store_save(slot, src, len) { if (fits(slot, len)) me.keep.slots[slot] = copy(me._mem(src, len)); else me.lost = true; },
      console_load: (dst, len) => fits(0, len) ? load(me.keep.shared, dst, len) : 0,
      console_save(src, len) { if (fits(0, len)) me.keep.shared = copy(me._mem(src, len)); else me.lost = true; },
      console_clear() { delete me.keep.shared; },
      score_get: () => me.keep.best || 0,
      score_best(v, low) {
        if (v < 0) return 0;
        const had = me.keep.best;
        if (had !== null && had !== undefined && (low ? v >= had : v <= had)) return 0;
        me.keep.best = v;
        return 1;
      },
      sound(cue) { me.sounds++; me.onSound(cue); },
      light() {},
      random: below => below <= 1 ? 0 : Math.floor(me.random() * below),
      battery_low: () => 0,
      go_home() { me.left = true; },
      /* Nobody else is in the room here. */
      near_count: () => 0, near_seat: () => 0, near_invite: () => -1, near_invite_for_us: () => 0,
      near_take_join: () => 0, near_publish() {}, near_end() {}, near_stop() {}, near_stop_later() {},
      near_turn_from: () => 0, near_silent_ms: () => 0x7FFFFFFF, near_away_ms: () => 0x7FFFFFFF,
      near_self: () => 0,
      near_fresh_session: (low, bits) => (Math.floor(me.random() * (64 >> bits)) << bits) | low,
    };
  }
}

/* The d-pad's or the remote's selector: the nearest stop that way, near ones
 * in line first (src/ui/FocusMath.h has the console's own rule). */
function nextStop(stops, from, way) {
  if (!stops.length) return -1;
  if (from < 0 || from >= stops.length) return 0;
  const mid = s => [s.x + s.w / 2, s.y + s.h / 2], [fx, fy] = mid(stops[from]);
  let best = -1, least = Infinity;
  for (const strict of [true, false]) {
    stops.forEach((s, i) => {
      if (i === from) return;
      const [x, y] = mid(s), dx = x - fx, dy = y - fy;
      const along = {left: -dx, right: dx, up: -dy, down: dy}[way];
      const aside = way === "left" || way === "right" ? Math.abs(dy) : Math.abs(dx);
      if (along <= 0 || (strict && aside > along)) return;
      if ((!strict) && (way === "left" || way === "right")) return;
      const cost = along + 2 * aside;
      if (cost < least) { least = cost; best = i; }
    });
    if (best >= 0) return best;
  }
  return from;
}

/* The same numbers every time a game is opened with the same seed, so that what
 * was pressed once can be pressed again. */
function seeded(seed) {
  let s = seed % 2147483646 + 1;
  return () => (s = s * 16807 % 2147483647) / 2147483647;
}

/* A game being played, frame by frame. Its clock counts frames, never the
 * time of day, so pressing the same things after the same frames plays the
 * same game. A press is {after, on, x, y}: how many frames after the last one,
 * what was written on what was pressed, and where, as parts of the area. */
const FRAME_MS = 20, HELD = 3;
class Session {
  constructor(bytes, w, h, options) {
    const o = options || {};
    this.area = new Area(w, h, o.fonts);
    this.game = new Game(this.area, Object.assign({}, o, {random: seeded(o.seed || 1)}));
    this.frames = 0; this.since = 0; this.held = 0; this.presses = [];
    this.game.open(bytes);
    this.run(3);
    this.since = 0;
  }
  run(n) {
    for (let i = 0; i < n; i++) {
      this.game.frame(++this.frames * FRAME_MS);
      this.since++;
      if (this.held && --this.held === 0) this.game.touch.down = 0;
    }
  }
  down(x, y) {
    const s = this.area.stops.find(b => x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h);
    this.presses.push({after: this.since, on: s ? this.area.labelOf(s) : "",
                       x: +(x / this.area.w).toFixed(3), y: +(y / this.area.h).toFixed(3)});
    this.since = 0;
    this.game.touch = {down: 1, x: x | 0, y: y | 0};
  }
  move(x, y) { if (this.game.touch.down) Object.assign(this.game.touch, {x: x | 0, y: y | 0}); }
  up() { this.held = this.game.touch.down ? 2 : 0; }
  tap(x, y) { this.down(x, y); this.held = HELD; }
  tapStop(s) { this.tap(s.x + (s.w >> 1), s.y + (s.h >> 1)); }
  said() { return this.area.words.map(o => o.s.trim()); }
}

/* Plays a kept check again. Returns null, or what went wrong, in words. */
const LONGEST = 3000;             // frames one press may wait: a minute
function replay(session, check) {
  for (const p of check.presses) {
    session.run(Math.max(HELD + 1, Math.min(p.after, LONGEST)));
    const named = p.on && session.area.stops.find(s => session.area.labelOf(s) === p.on);
    if (p.on && !named) return 'There was no "' + p.on + '" to press any more.';
    if (named) session.tapStop(named);
    else session.tap(Math.round(p.x * session.area.w), Math.round(p.y * session.area.h));
  }
  session.run(Math.max(HELD + 1, Math.min(check.after || 0, LONGEST)));
  const said = session.said(), gone = check.sees.filter(w => !said.includes(w));
  if (!gone.length) return null;
  return "The screen no longer said " + gone.map(w => '"' + w + '"').join(" or ") +
    (said.length ? ". It said " + said.slice(0, 6).map(w => '"' + w + '"').join(", ") + "." : ". It said nothing.");
}

root.BrainoConsole = {Area, Game, GameStopped, Session, nextStop, replay, BAR, FRAME_MS};
if (typeof module !== "undefined" && module.exports) module.exports = root.BrainoConsole;
})(typeof globalThis !== "undefined" ? globalThis : this);
