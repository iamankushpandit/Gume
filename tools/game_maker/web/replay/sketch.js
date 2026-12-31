// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A stand-in for the engine: plays a description until the real game is there.
 *
 * Tracing and things that move are here, which are the storyboard's games; the
 * other kinds are in sketch-parts.js. The real game is a game.wasm in
 * player.js; the stage uses that one whenever the server has it. */

import {PARTS} from "./sketch-parts.js";

const get = name => fetch("/replay/" + name).then(r => r.json());
const LETTERS = await get("letters.json");
export const LIBRARY = await fetch("/pictures.json").then(r => r.json());        // {name: {words, grid}}
const PICTURES = Object.fromEntries(Object.entries(LIBRARY).map(([k, v]) => [k, v.grid]));
let COLOURS = [];
export const setColours = list => { COLOURS = list; };
const colour = name => (COLOURS.find(c => c.name === name) || {hex: "#ffffff"}).hex;

/* A 16x16 picture onto a canvas; one the maker has none of is a plain shape. */
export function drawPicture(c, game, name, x, y, size) {
  const has = game && game.pictures && game.pictures[name];
  const rows = has && has.grid || PICTURES[has && has.library || name];
  if (!rows) {
    c.fillStyle = colour("violet");
    c.beginPath(); c.roundRect(x + size * .12, y + size * .12, size * .76, size * .76, size * .2); c.fill();
    return false;
  }
  const s = size / 16;
  rows.forEach((row, r) => [...row].forEach((d, i) => {
    if (d === ".") return;
    c.fillStyle = COLOURS[parseInt(d, 16)].hex;
    const k = c.getTransform().a || 1, on = v => Math.round(v * k) / k;     // whole pixels of the screen, so no seams
    const x0 = on(x + i * s), y0 = on(y + r * s);
    c.fillRect(x0, y0, on(x + (i + 1) * s) - x0, on(y + (r + 1) * s) - y0);
  }));
  return true;
}

/* A letter's strokes in a box, centred. */
function strokesOf(glyph, x, y, w, h) {
  const strokes = LETTERS[glyph];
  if (!strokes) return null;
  const xs = [], ys = [];
  strokes.forEach(s => s.forEach((v, i) => (i % 2 ? ys : xs).push(v)));
  const x0 = Math.min(...xs), y0 = Math.min(...ys), gw = Math.max(...xs) - x0, gh = Math.max(...ys) - y0;
  const k = Math.min(w / gw, h / gh, h / 90), ox = x + (w - gw * k) / 2 - x0 * k, oy = y + (h - gh * k) / 2 - y0 * k;
  return strokes.map(s => {
    const out = [];
    for (let i = 0; i < s.length; i += 2) out.push([ox + s[i] * k, oy + s[i + 1] * k]);
    return out;
  });
}
function pen(c, points, width, ink) {
  if (!points.length) return;
  c.strokeStyle = ink; c.lineWidth = width; c.lineCap = c.lineJoin = "round";
  c.beginPath(); c.moveTo(...points[0]);
  points.length === 1 ? c.lineTo(points[0][0] + .1, points[0][1]) : points.slice(1).forEach(p => c.lineTo(...p));
  c.stroke();
}

export class Sketch {
  /* options: page (open there), still (one picture, no play), demo (it plays itself) */
  constructor(canvas, game, w, h, options = {}) {
    Object.assign(this, {canvas, w, h, o: options, finger: {down: false, x: w / 2, y: h * .8, fresh: false}});
    this.c = canvas.getContext("2d");
    this.u = Math.min(w / 320, h / 210);
    this.seed = 7; this.points = 0; this.n = 0; this.t = 0; this.flash = 0;
    this.update(game);
    this.go(options.page ?? (options.demo ? this.first("play") : 0));
    if (options.still) this.sample();
    this.fit(); this.draw();
    if (!options.still) {
      let last = performance.now();
      const step = now => {
        if (this.closed) return;
        this.raf = requestAnimationFrame(step);
        if (now - last < 24) return;
        this.tick(Math.min(.08, (now - last) / 1000)); last = now;
        this.draw();
      };
      this.raf = requestAnimationFrame(step);
    }
  }
  fit() {
    const k = Math.max(1, Math.min(3, (this.canvas.clientWidth || this.w) * (window.devicePixelRatio || 1) / this.w));
    this.canvas.width = Math.round(this.w * k); this.canvas.height = Math.round(this.h * k);
    this.c.setTransform(this.canvas.width / this.w, 0, 0, this.canvas.height / this.h, 0, 0);
    this.c.imageSmoothingEnabled = false;
  }
  close() { this.closed = true; cancelAnimationFrame(this.raf); }
  random() { return (this.seed = this.seed * 16807 % 2147483647) / 2147483647; }
  first(kind) { return this.game.pages.findIndex(p => p.kind === kind); }
  /* The kind of game, where sketch-parts.js draws it. */
  get part() { return PARTS[this.game.parts?.main]; }
  get ink() { return colour(this.game.look.ink); }
  get accent() { return colour(this.game.look.accent); }
  picture(name, x, y, size) { return drawPicture(this.c, this.game, name, x, y, size); }
  round() {
    const g = this.game, p = g[g.parts?.main], all = p?.items?.length || 1;
    return Math.min(p?.round || all, all);
  }
  next() {
    if (++this.n >= this.round()) this.over(true); else this.go(this.first("play"));
  }
  get page() { return this.game.pages[this.at] || this.game.pages[0]; }

  /* A changed game goes on from where it was. */
  update(game) {
    const was = this.game;
    this.game = game;
    if (was && was.pages[this.at] && was.pages[this.at].kind !== game.pages[this.at]?.kind) this.at = Math.max(0, this.first(was.pages[this.at].kind));
    if (game.move) {
      const old = this.things || [];
      this.things = game.move.things.flatMap((d, k) => Array.from({length: d.moves === "player" ? 1 : d.many}, (_, i) => {
        const had = old.find(t => t.d.name === d.name && t.i === i);
        return had ? Object.assign(had, {d}) : this.place({d, i, k}, true);
      }));
      this.player = this.things.find(t => t.d.moves === "player");
    }
    if (was && game.numbers.lives !== was.numbers.lives) this.lives = game.numbers.lives;
    if (was && this.page?.kind === "play") this.part?.begin(this);
    if (game.trace && this.page?.kind === "play" && !(this.o.still)) this.letter();
  }
  size(d) { return 16 * [0, 1.5, 2.5, 3.5][d.big || 1] * this.u; }
  place(t, anywhere) {
    const s = this.size(t.d), r = this.random();
    if (this.jumps) return this.placeOnGround(t, s, r);
    if (t.d.moves === "player") return Object.assign(t, {x: this.w / 2, y: this.game.move.steer === "side to side" ? this.h - s * .75 : this.h * .72, v: 0});
    const x = s / 2 + this.random() * (this.w - s), y = s / 2 + this.random() * (this.h - s);
    const at = {falls: [x, -s - r * this.h * .8], rises: [x, this.h + s + r * this.h * .8], across: [-s - r * this.w * .8, y],
                chases: [x, -s], still: [x, 24 * this.u + s / 2 + r * (this.h * .5 - s)]}[t.d.moves];
    if (anywhere && t.d.moves === "falls") at[1] = r * this.h * .55;
    return Object.assign(t, {x: at[0], y: at[1]});
  }
  /* Where the player jumps: what lies on the ground comes from the right with
   * room for a jump between, and good things fly where a jump gets them. */
  get jumps() { return this.game.move?.steer === "tap to jump"; }
  get floor() { return this.h * .84; }
  leap() {
    const d = this.game.move.things, me = this.size(d.find(x => x.moves === "player")), them = Math.max(0, ...d.filter(x => x.moves === "along").map(x => this.size(x)));
    const n = this.game.numbers, grown = n.harder === "faster" || n.harder === "both" ? 1 + Math.min(1.2, this.t / 60) : 1;
    const pace = (18 + 20 * n.speed) * 1.2 * this.u * grown;        // of the ground, in a second
    return {pace, high: Math.max(me, them) * 1.3, long: (me + them) * .8 / pace + .45};
  }
  placeOnGround(t, s, r) {
    if (t.d.moves === "player") return Object.assign(t, {x: this.w * .25, y: this.floor - s / 2, v: 0});
    const {pace, high, long} = this.leap(), low = t.d.moves === "along";
    const last = Math.max(this.w, ...(this.things || []).filter(o => low && o !== t && o.d.moves === "along").map(o => o.x));
    return Object.assign(t, low ? {x: last + s + pace * (long + .5 + r), y: this.floor - s / 2} : {x: this.w * (1.1 + r), y: this.floor - s / 2 - high * (.8 + .2 * this.random())});
  }
  go(at) {
    this.at = Math.max(0, at);
    const kind = this.page.kind;
    if (kind === "play") { this.clock = this.game.numbers.seconds; if (this.game.trace) this.letter(); this.part?.begin(this); }
    this.pressed = null;
  }
  restart() {
    this.points = 0; this.n = 0; this.t = 0; this.lives = this.game.numbers.lives;
    this.things?.forEach(t => this.place(t, t.d.moves !== "life"));
    this.go(this.first("play"));
  }
  letter() {
    const t = this.game.trace;
    this.item = t.items[(this.n + (this.from || 0)) % t.items.length];
    const side = this.item.word || this.item.picture, top = 26 * this.u, low = 44 * this.u;
    this.strokes = strokesOf(this.item.glyph, 14 * this.u, top, (side ? this.w * .58 : this.w) - 28 * this.u, this.h - top - low) || [[[this.w / 2, this.h / 2]]];
    this.done = 0; this.total = this.strokes.reduce((n, s) => n + s.length, 0);
  }
  /* What a still picture of a page shows. */
  sample() {
    const g = this.game, kind = this.page.kind, goal = g.numbers.goal;
    this.lives = g.numbers.lives;
    this.points = kind === "play" ? (goal ? 4 : 0) : kind === "lost" ? 7 : goal || (g.trace || this.part ? this.round() : 20);
    if (this.part) { this.part.begin(this); if (kind === "play") this.points = 0; }
    if (g.trace) { this.letter(); this.done = kind === "play" ? Math.floor(this.total * .3) : 0; }
    if (g.move && kind === "play") {
      const spots = [[.2, .2], [.72, .5], [.5, .26], [.88, .16], [.34, .5], [.62, .14]];
      let i = 0;
      this.things.forEach(t => {
        if (t === this.player) return;
        const s = spots[i++ % spots.length], low = t.d.moves === "along";
        t.x = (low ? [.55, .85, 1.2][i % 3] : s[0]) * this.w; t.y = low ? this.floor - this.size(t.d) / 2 : s[1] * this.h;
      });
    }
  }

  tick(dt) {
    this.t += dt; this.flash = Math.max(0, this.flash - dt);
    if (this.page.kind !== "play") { this.finger.fresh = false; return; }
    const n = this.game.numbers;
    if (n.seconds && !this.o.demo && (this.clock -= dt) <= 0) return this.over(!n.goal);
    if (this.game.trace) this.trace(); else if (this.game.move) this.move(dt);
    this.finger.fresh = false;
  }
  over(won) { this.go(Math.max(won ? this.first("end") : this.first("lost"), won ? 0 : this.first("end"))); }
  trace() {
    const f = this.finger, near = [0, 26, 18, 12][this.game.trace.care] * this.u;
    if (this.o.demo) { this.done = Math.floor(this.t * 22) % (this.total + 20); return; }
    if (!f.down) return;
    for (let k = 0; k < 12 && this.done < this.total; k++) {
      const [x, y] = this.pointAt(this.done);
      if (Math.hypot(x - f.x, y - f.y) > near) break;
      this.done++;
    }
    if (this.done < this.total) return;
    this.points++;
    const right = this.first("right");
    right >= 0 ? this.go(right) : this.nextLetter();
  }
  nextLetter() {
    this.n++;
    const t = this.game.trace;
    if (this.n >= Math.min(t.round, t.items.length)) { this.from = ((this.from || 0) + this.n) % t.items.length; this.over(true); }
    else this.go(this.first("play"));
  }
  pointAt(i) { for (const s of this.strokes) { if (i < s.length) return s[i]; i -= s.length; } return this.strokes.at(-1).at(-1); }
  move(dt) {
    const p = this.player, f = this.finger, steer = this.game.move.steer, n = this.game.numbers, u = this.u;
    if (this.o.demo) this.demo();
    if (this.jumps) { this.jump(dt); return; }
    const half = this.size(p.d) / 2, fast = 420 * u * dt;
    if (steer === "tap to rise") {
      if (f.fresh) p.v = -120 * u;
      p.v += 230 * u * dt; p.y += p.v * dt;
      if (p.y > this.h - half) { p.y = this.h - half; p.v = 0; }
      if (p.y < half) { p.y = half; p.v = 0; }
      p.x += (this.w * .3 - p.x) * dt * 4;
    } else if (f.down) {
      p.x += Math.max(-fast, Math.min(fast, f.x - p.x));
      if (steer === "follow finger") p.y += Math.max(-fast, Math.min(fast, f.y - p.y));
    }
    if (steer === "side to side") p.y = this.h - half * 1.5;
    p.x = Math.max(half, Math.min(this.w - half, p.x)); p.y = Math.max(half, Math.min(this.h - half, p.y));
    const grown = n.harder === "faster" || n.harder === "both" ? 1 + Math.min(1.2, this.t / 60) : 1;
    const v = (18 + 20 * n.speed) * u * grown * dt;
    for (const t of this.things) {
      if (t === p) continue;
      // What falls comes across instead where the player can only go up and down.
      const way = steer === "tap to rise" && t.d.moves === "falls" ? "comes" : t.d.moves;
      if (way === "comes") { t.x -= v * 1.2; if (t.y < 30 * u || t.y > this.h) t.y = 30 * u + this.random() * (this.h - 60 * u); if (t.x < -30 * u) t.x = this.w + 30 * u + this.random() * 80 * u; }
      if (way === "falls") t.y += v;
      if (way === "rises") t.y -= v;
      if (way === "across") t.x += v;
      if (way === "chases") { const d = Math.hypot(p.x - t.x, p.y - t.y) || 1; t.x += (p.x - t.x) / d * v * .7; t.y += (p.y - t.y) / d * v * .7; }
      if (way !== "comes" && (t.y > this.h + 40 * u || t.y < -this.h || t.x > this.w + 40 * u)) this.place(t);
      if (Math.hypot(p.x - t.x, p.y - t.y) < (this.size(t.d) + this.size(p.d)) * .36) this.touch(t);
    }
  }
  jump(dt) {
    const p = this.player, f = this.finger, n = this.game.numbers, {pace, high, long} = this.leap(), rest = this.floor - this.size(p.d) / 2;
    if (f.fresh) this.asked = this.t;
    if (p.y >= rest && this.t - (this.asked ?? -1) < .15) { p.v = -4 * high / long; this.asked = -1; }        // a tap just before it lands counts
    p.v += 8 * high / long / long * dt; p.y += p.v * dt;
    if (p.y >= rest) { p.y = rest; p.v = 0; }
    for (const t of this.things) {
      if (t === p) continue;
      t.x -= pace * dt;
      if (t.x < -this.size(t.d)) {
        this.place(t);
        if (t.d.away === "point") { this.points++; if (n.goal && this.points >= n.goal && !this.o.demo) this.over(true); }
      } else if (Math.hypot(p.x - t.x, p.y - t.y) < (this.size(t.d) + this.size(p.d)) * .36) this.touch(t);
    }
  }
  touch(t) {
    const n = this.game.numbers, what = t.d.touch;
    if (what === "nothing" || what === "wall") return;
    this.place(t); if (this.game.move.steer === "tap to rise") t.x = this.w + 40 * this.u;
    if (what === "point") { this.points++; if (n.goal && this.points >= n.goal && !this.o.demo) this.over(true); }
    if (what === "win" && !this.o.demo) this.over(true);
    if (what === "life") { this.flash = .4; if (n.lives && !this.o.demo && --this.lives <= 0) this.over(false); }
  }
  demo() {
    const p = this.player, f = this.finger, steer = this.game.move.steer;
    if (this.jumps) {
      const {pace, long} = this.leap(), near = this.things.filter(t => t !== p && t.x > p.x).sort((a, b) => a.x - b.x)[0];
      if (near && near.x - p.x < pace * long / 2 && !p.v) { f.fresh = true; this.tapped = this.t; }
      return;
    }
    const goals = this.things.filter(t => t.d.touch === "point" && t.y > 0 && (steer === "tap to rise" ? t.x > p.x : true));
    const g = goals.sort((a, b) => steer === "side to side" ? b.y - a.y : Math.hypot(a.x - p.x, a.y - p.y) - Math.hypot(b.x - p.x, b.y - p.y))[0];
    if (!g) return;
    if (steer === "tap to rise") { if (p.y > g.y + 8 * this.u && p.v > -20) { f.fresh = true; this.tapped = this.t; } return; }
    const slow = 3.2 * this.u;
    f.down = true; f.x += Math.max(-slow, Math.min(slow, g.x - f.x)); f.y += Math.max(-slow, Math.min(slow, g.y - f.y));
  }

  /* A finger, a mouse, or the arrow keys' own finger. */
  down(x, y) {
    Object.assign(this.finger, {down: true, x, y, fresh: true});
    const b = this.buttons.find(b => x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h);
    if (b) this.press(b);
  }
  drag(x, y) { Object.assign(this.finger, {x, y}); }
  up() { this.finger.down = false; }
  press(b) {
    if (b.goes.does) b.goes.does();
    else if (b.goes === "again" || b.goes === "play" && this.page.kind === "start") this.restart();
    else if (b.goes === "redo") this.letter();
    else if (b.goes === "play" && this.game.trace) this.nextLetter();
    else if (b.goes === "play" && this.part) this.next();
    else this.go(0);
    this.finger.down = false;
    this.draw();
  }
  enter() { if (this.page.kind !== "play" && this.buttons[0]) { this.press(this.buttons[0]); return true; } return false; }

  words(line) {
    const g = this.game;
    const v = {title: g.title, score: this.points, goal: g.numbers.goal, lives: this.lives, n: this.n + 1,
               of: this.round(), it: this.item?.glyph || this.item?.answer || this.item?.thing || ""};
    return line.replace(/\{(\w+)\}/g, (m, k) => v[k] ?? m);
  }
  said() { return this.page.words.map(l => this.words(l)); }
  text(s, x, y, size, ink, align = "center", weight = 700, most = this.w - 16 * this.u) {
    const c = this.c;
    c.font = `${weight} ${size}px system-ui, "Segoe UI", sans-serif`;
    const wide = c.measureText(s).width;
    if (wide > most) c.font = `${weight} ${size * most / wide}px system-ui, "Segoe UI", sans-serif`;
    c.fillStyle = ink; c.textAlign = align; c.textBaseline = "middle"; c.fillText(s, x, y);
  }
  button(label, x, y, w, h, goes, quiet) {
    const c = this.c, u = this.u;
    this.buttons.push({x, y, w, h, goes, label});
    c.fillStyle = quiet ? "#2b3170" : colour(this.game.look.accent); c.strokeStyle = "#fff"; c.lineWidth = 1.2 * u;
    c.beginPath(); c.roundRect(x, y, w, h, 6 * u); c.fill(); c.stroke();
    this.text(label, x + w / 2, y + h / 2 + u, 16 * u, quiet ? "#fff" : "#12141a", "center", 700, w - 8 * u);
  }
  letters(line, y, tall) {
    const all = line.split(" ").filter(Boolean);
    if (!this.game.trace || !all.length || !all.every(g => LETTERS[g])) return false;
    const w = Math.min(46 * this.u * tall / (40 * this.u), (this.w - 20 * this.u) / all.length), x = this.w / 2 - w * all.length / 2;
    all.forEach((g, i) => strokesOf(g, x + i * w + w * .1, y - tall / 2, w * .8, tall).forEach(s => pen(this.c, s, tall * .07, colour(this.game.look.ink))));
    return true;
  }
  draw() {
    const c = this.c, g = this.game;
    this.buttons = [];
    c.fillStyle = colour(g.look.ground); c.fillRect(0, 0, this.w, this.h);
    this.page.kind === "play" ? (g.trace ? this.drawTrace() : this.part ? this.drawPart() : this.drawMove()) : this.drawPage();
    const f = this.finger;
    if (this.o.demo && g.move?.steer === "follow finger") { c.fillStyle = "rgba(255,255,255,.85)"; c.beginPath(); c.arc(f.x, f.y + 12 * this.u, 9 * this.u, 0, 7); c.fill(); }
    if (this.o.demo && this.t - (this.tapped ?? -9) < .18) { c.strokeStyle = "#fff"; c.lineWidth = 4 * this.u; c.beginPath(); c.arc(this.w * .82, this.h * .8, 16 * this.u, 0, 7); c.stroke(); }
    if (this.ring) { c.strokeStyle = "#fff"; c.lineWidth = 2 * this.u; c.beginPath(); c.arc(this.ring[0], this.ring[1], 10 * this.u, 0, 7); c.stroke(); }
  }
  drawPart() {
    this.part.draw(this);
    if (this.flash && Math.floor(this.flash * 20) % 2) { this.c.strokeStyle = "#e2495a"; this.c.lineWidth = 6 * this.u; this.c.strokeRect(0, 0, this.w, this.h); }
    this.text(this.words(this.page.words[0] || ""), 10 * this.u, 14 * this.u, 14 * this.u, "#fff", "left", 600, this.w * .6);
    for (let i = 0; i < (this.lives ?? 0); i++) this.heart(this.w - (14 + i * 17) * this.u, 14 * this.u, 6 * this.u);
  }
  drawPage() {
    const p = this.page, u = this.u, tall = this.h > this.w ? 1.35 : 1;
    const rows = p.words.map((w, i) => {
      const line = this.words(w), it = w === "{it}";
      return {h: (it ? 84 : i ? 34 : 38) * u * tall, draw: y => {
        if (this.letters(line, y, (it ? 74 : 30) * u * tall)) return;
        this.text(line, this.w / 2, y, (it ? 60 : i ? 20 : 26) * u * Math.sqrt(tall), it || (i && p.kind === "lost") ? colour(g.look.ink) : i ? colour("leaf") : p.kind === "lost" ? colour(g.look.ink) : colour(g.look.accent));
      }};
    }), g = this.game;
    if (p.picture) rows.splice(p.kind === "lost" ? rows.length : 1, 0, {h: 72 * u * tall, draw: y => drawPicture(this.c, g, p.picture, this.w / 2 - 32 * u * tall, y - 32 * u * tall, 64 * u * tall)});
    p.buttons.forEach(b => rows.push({h: 46 * u, draw: y => this.button(b.label, this.w / 2 - 52 * u, y - 18 * u + 4 * u, 104 * u, 36 * u, b.goes)}));
    let y = (this.h - rows.reduce((n, r) => n + r.h, 0)) / 2;
    rows.forEach(r => { r.draw(y + r.h / 2); y += r.h; });
  }
  drawTrace() {
    const u = this.u, c = this.c, it = this.item, t = this.game.trace;
    this.strokes.forEach(s => pen(c, s, 15 * u, "#3b4380"));
    let left = this.done;
    this.strokes.forEach(s => { if (left > 0) pen(c, s.slice(0, left), 6 * u, colour(this.game.look.accent)); left -= s.length; });
    if (t.guide === "dots") {
      let i = 0;
      this.strokes.forEach(s => s.forEach((p, k) => { if (i++ >= this.done && (k % 4 === 0 || k === s.length - 1)) { c.fillStyle = "#fff"; c.beginPath(); c.arc(p[0], p[1], 2.4 * u, 0, 7); c.fill(); } }));
    }
    if (t.guide !== "none" && this.done < this.total) {
      const [x, y] = this.pointAt(this.done), [nx, ny] = this.pointAt(Math.min(this.total - 1, this.done + 3)), a = Math.atan2(ny - y, nx - x);
      c.fillStyle = colour("orange"); c.save(); c.translate(x, y); c.rotate(a);
      c.beginPath(); c.moveTo(11 * u, 0); c.lineTo(-6 * u, -8 * u); c.lineTo(-6 * u, 8 * u); c.fill(); c.restore();
    }
    const mid = this.w * .79;
    if (it.word || it.picture) {
      const has = it.picture && (this.game.pictures[it.picture]?.grid || PICTURES[this.game.pictures[it.picture]?.library]);
      if (has) drawPicture(c, this.game, it.picture, mid - 32 * u, this.h * .24, 64 * u);
      if (it.word) this.text(it.word, mid, has ? this.h * .24 + 80 * u : this.h * .48, 22 * u, "#fff", "center", 600, this.w * .38);
    }
    this.text(this.words(this.page.words[0] || ""), 10 * u, 14 * u, 14 * u, "#fff", "left", 600);
    this.button("Again", 14 * u, this.h - 38 * u, 84 * u, 30 * u, "redo", true);
  }
  drawMove() {
    const u = this.u, c = this.c, n = this.game.numbers;
    if (this.game.move.steer === "tap to rise" && this.o.still) this.player.x = this.w * .3;
    if (this.jumps) { c.fillStyle = colour(this.game.move.ground); c.fillRect(0, this.floor, this.w, this.h - this.floor); }
    [...this.things].sort((a, b) => (a === this.player) - (b === this.player)).forEach(t => {
      if (t === this.player && this.flash && Math.floor(this.flash * 20) % 2) return;
      const s = this.size(t.d);
      if (!drawPicture(c, this.game, t.d.picture, t.x - s / 2, t.y - s / 2, s)) this.text(t.d.name, t.x, t.y, 10 * u, "#fff");
    });
    this.text(this.words(this.page.words[0] || ""), 10 * u, 14 * u, 15 * u, "#fff", "left", 600);
    if (n.seconds) this.text(Math.ceil(this.clock ?? n.seconds) + " s", this.w - 10 * u, 14 * u, 15 * u, "#fff", "right", 600);
    for (let i = 0; i < (this.lives ?? n.lives); i++) this.heart(this.w - (18 + i * 18) * u, this.h - 14 * u, 7 * u);
  }
  heart(x, y, r) {
    const c = this.c;
    c.fillStyle = "#e2495a"; c.strokeStyle = "#fff"; c.lineWidth = this.u;
    c.beginPath(); c.moveTo(x, y + r); c.bezierCurveTo(x - r * 2, y - r * .4, x - r * .8, y - r * 1.5, x, y - r * .4);
    c.bezierCurveTo(x + r * .8, y - r * 1.5, x + r * 2, y - r * .4, x, y + r); c.fill(); c.stroke();
  }
}
