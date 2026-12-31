// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The game, on the screen the whole time, in the shape of any console. */

import {$, h, PAGE, W} from "/common.js";
import {Sketch, drawPicture, setColours} from "/replay/sketch.js";
import {Player, program} from "/player.js";
import {Console, possible} from "/console-page.js";

setColours(PAGE.colours);
export {drawPicture};

/* Where the real game is, once the server says that it can make one: before
 * that, and for a replayed talk, the sketch stands in for it. */
let real = "";
const kind = (g, k) => g.pages[k]?.kind;
const sketch = (canvas, g, w, h, options) => new Sketch(canvas, g, w, h, options);

/* A small moving or still picture of a game. Returns what has to be closed.
 * `url`: the folder of that game's files, the one on the stage when not given. */
export function preview(canvas, g, options, url = real) {
  canvas.width = 320; canvas.height = 210;
  const old = options.still && stills.get(options.page);
  if (old && url) canvas.getContext("2d").drawImage(old, 0, 0, 320, 210);     // no blank while the new one is made
  if (!url || !engine) return sketch(canvas, g, 320, 210, options);
  let is = null, closed = false;
  program(g, `${url}/${options.still ? `page-${options.page}` : "game"}.wasm`).then(m => {
    if (closed) return;
    is = m ? new Player(canvas, m, g, 320, 210, {...options, still: options.still && frames(g, options.page), skip: options.demo && starts(g)}) : sketch(canvas, g, 320, 210, options);
    if (options.still && url === real) stills.set(options.page, canvas);
  });
  return {close() { closed = true; is?.close(); }};
}
const stills = new Map();
/* The middle of play is what tells one game from another: a few seconds of it go by first. */
const frames = (g, k) => kind(g, k) === "play" && g.move ? 150 : 1;
/* The button of the first page that begins the game, counted from 1. */
const starts = g => kind(g, 0) === "start" ? Math.max(1, g.pages[0].buttons.findIndex(b => b.goes === "play") + 1) : 0;
export function picture(game, name, size = 48) {
  const c = h("canvas", {width: size, height: size, "aria-hidden": "true"});
  drawPicture(c.getContext("2d"), game, name, 0, 0, size);
  return c;
}

let shape = PAGE.shapes[0], game = null, playing = null, engine = false, opening = 0, looking = -1, paused = false, ring, screen, canvas, bar, said, hint, undo, redo, finger;

export function setup({onUndo, onRedo}) {
  const pickShape = h("select", {"aria-label": W.stage_on, onchange: e => { shape = PAGE.shapes.find(s => s.key === e.target.value); open(); }},
    PAGE.shapes.map(s => h("option", {value: s.key}, s.name)));
  undo = h("button", {type: "button", class: "btn", onclick: onUndo}, W.undo);
  redo = h("button", {type: "button", class: "btn", onclick: onRedo}, W.redo);
  canvas = h("canvas", {"aria-hidden": "true"});
  screen = h("div", {class: "screen", tabindex: "0", role: "application", "aria-label": W.stage_keys, "aria-describedby": "stage-said"}, canvas, ring = h("div", {class: "ring", "aria-hidden": "true", hidden: true}));
  bar = h("div", {class: "bar", "aria-hidden": "true"});
  said = h("p", {class: "hide", id: "stage-said"});
  hint = h("span", {class: "muted"});
  $("stage").setAttribute("aria-label", W.stage);
  $("stage").append(
    h("div", {class: "sbar"}, h("label", {}, h("span", {}, W.stage_on), pickShape), h("span", {class: "gap"}), undo, redo),
    h("div", {class: "dev"}, bar, screen), said,
    h("div", {class: "under"}, hint, h("button", {type: "button", class: "btn", id: "from-start", hidden: true, onclick: () => open(0)}, W.play_again)));

  const at = e => { const r = canvas.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * shape.w, (e.clientY - r.top) / r.height * shape.h]; };
  screen.addEventListener("pointerdown", e => {
    if (!playing || dimmed()) return;
    touched = true;
    screen.setPointerCapture(e.pointerId); e.preventDefault(); screen.focus({preventScroll: true});
    if (playing instanceof Sketch) playing.ring = null;
    playing.down(...at(e));
  });
  screen.addEventListener("pointermove", e => playing?.finger.down && playing.drag(...at(e)));
  for (const end of ["pointerup", "pointercancel"]) screen.addEventListener(end, () => playing?.up());

  /* Keys move a finger of their own, so a game made for a finger can be tried
   * from a keyboard too. */
  const ways = {ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1]}, held = new Set();
  let moving = 0;
  const step = () => {
    moving = 0;
    if (!held.size || !playing) return;
    const by = shape.w / 90;
    held.forEach(k => { finger[0] = Math.max(0, Math.min(shape.w, finger[0] + ways[k][0] * by)); finger[1] = Math.max(0, Math.min(shape.h, finger[1] + ways[k][1] * by)); });
    if (playing instanceof Sketch) playing.ring = finger;
    else playing.mark({x: finger[0] - 8, y: finger[1] - 8, w: 16, h: 16});
    if (playing.finger.down) playing.drag(...finger); else playing.down(...finger);
    moving = requestAnimationFrame(step);
  };
  screen.addEventListener("keydown", e => {
    if (!playing || dimmed()) return;
    if (byButtons() && (ways[e.key] || e.key === "Enter" || e.key === " ")) {
      e.preventDefault();
      if (!e.repeat) playing.keys(e.key, true);
      return;
    }
    if (ways[e.key]) {
      e.preventDefault(); held.add(e.key);
      if (!moving) { const p = playing.player; if (p && !playing.ring) finger = [p.x, p.y]; step(); }
    } else if ((e.key === "Enter" || e.key === " ") && !e.repeat) {
      e.preventDefault();
      if (!playing.enter?.()) { playing.down(...finger); setTimeout(() => playing?.up(), 80); }
    }
  });
  screen.addEventListener("keyup", e => { if (playing instanceof Player && !held.size) playing.keys(e.key, false) || playing.up(); if (held.delete(e.key) && !held.size) playing?.up(); });
  screen.addEventListener("blur", () => { held.clear(); playing?.up(); });
  addEventListener("resize", () => { if (game && !$("stage").hidden) fit(); });
  let before = "";
  setInterval(() => {                    // what is on the screen, for somebody who cannot see it
    const now = playing && !playing.closed ? W.stage_says + ": " + playing.said().join(". ") : "";
    if (now !== before) said.textContent = before = now;
  }, 1000);
}

/* With the real game the keys go from button to button, as a console's do. A
 * finger of their own is left for what is drawn or dragged. */
const byButtons = () => playing instanceof Player && playing.stops.length > 0;
const dimmed = () => (shape.lacks || []).includes(game?.trace ? "drawing" : game?.move?.steer === "follow finger" ? "dragging" : "");

function fit() {
  const wide = matchMedia("(min-width:900px)").matches, room = $("stage").clientWidth - (wide ? 46 : 24);
  const tall = innerHeight * (wide ? .5 : .33) - 20;
  const k = Math.min(room / shape.w, tall / (shape.h + shape.bar), 3);
  Object.assign(screen.style, {width: shape.w * k + "px", height: shape.h * k + "px"});
  Object.assign(bar.style, {height: shape.bar * k + "px", fontSize: shape.bar * k * .5 + "px"});
  if (whole) Object.assign(whole.el.style, {width: shape.w * k + "px", height: (shape.h + shape.bar) * k + "px"});
  playing?.fit();
  // What is scrolled to must not land under the game, which stays at the top on a phone.
  document.documentElement.style.scrollPaddingTop = wide ? "" : $("stage").offsetHeight + 60 + "px";
}
/* The whole console, once the game is whole: it starts while the game alone is
 * there, and takes its place unless somebody is already playing that. */
let whole = null, wholeOf = "", wanted = false, touched = false, begins = true, keyboard = false;
addEventListener("keydown", () => { keyboard = true; }, true);
addEventListener("pointerdown", () => { keyboard = false; }, true);
function drop() { whole?.close(); whole = null; wholeOf = ""; swap(false); }
function swap(on) {
  whole?.show(on);
  screen.hidden = bar.hidden = on;
  if (on) { opening++; playing?.close(); playing = null; looking = -1; canvas.dataset.by = "console"; }
}
async function console_() {
  const at = real, of = shape.key;
  if (!wanted || keyboard || !engine || !at || dimmed() || shape.key === "upright" || !await possible() || at !== real || of !== shape.key || paused) return;
  if (whole && wholeOf === of) { if (whole.from !== at || whole.ready) whole.play(at); return; }
  drop(); wholeOf = of;
  whole = new Console(screen.parentElement, shape, game, at, {
    ready() { if (begins && !touched && wanted) { swap(true); fit(); } },
    gone: () => { drop(); if (!playing) open(0); },
    keys() { keyboard = true; swap(false); open(0).then(() => screen.focus({preventScroll: true})); }
  });
}
/* From here on the whole console is wanted, or not. */
export function wantConsole(on) {
  if (on === wanted) return;
  wanted = on;
  if (on) { if (begins) console_(); } else { const was = whole; drop(); if (was && game && !playing && !paused) open(); }
}
/* page: open there; none: in the middle of play, or where the game was. */
async function open(page) {
  const mine = ++opening, g = game, first = g?.pages.findIndex(p => p.kind === "play");
  if (!g || paused) { playing?.close(); return; }
  whole?.show(false); screen.hidden = bar.hidden = touched = false;
  begins = !page;                        // a page chosen on the board stays: a console opens at the first
  fit(); words();
  const still = page !== undefined && !["play", "start"].includes(kind(g, page));
  const m = engine && real && await program(g, `${real}/${still ? "page-" + page : "game"}.wasm`);
  if (mine !== opening) return;
  const at = playing instanceof Sketch ? playing.at : first;
  playing?.close();
  if (m) playing = new Player(canvas, m, g, shape.w, shape.h, {still, skip: page !== 0 && !still && starts(g), ring});
  else {
    playing = sketch(canvas, g, shape.w, shape.h, {page: page ?? at});
    if (still) playing.sample();
  }
  looking = still ? page : -1;
  canvas.dataset.part = game.parts?.main || ""; canvas.dataset.by = m ? "engine" : "sketch";
  finger = [shape.w / 2, shape.h * .7];
  fit(); words();
  if (begins) console_();
}
function words() {
  bar.textContent = game.title;
  const no = dimmed();
  screen.parentElement.classList.toggle("dim", !!no);
  hint.textContent = no ? PAGE.keys_only : PAGE.hints[game.trace ? "trace" : game.move?.steer] || "";
}

/* A name or a line was changed inside the version that is there: nobody's play
 * is stopped for it, but what is opened from now on is the game as it is. So it
 * has an address of its own, <version>.<change>, or the old file would be played
 * again and another one put on the card. */
let changes = 0;
export function changed(next) {
  if (!game) return;
  changes++; game = next;
  if (real) real = real.replace(/[.][0-9]+$/, "." + changes);
  words();
}
/* A version of the game. A new talk opens it; a change goes on from where it was. */
export function show(next, fresh, from = {}) {
  engine = !!from.engine; real = engine && next ? `/api/game/${next.id}/${from.version}.${changes}` : "";
  if (fresh) stills.clear();
  game = next;
  $("stage").hidden = !game || paused;
  if (!game) { opening++; playing?.close(); playing = null; drop(); return; }
  if (whole && !whole.el.hidden && !fresh) { words(); console_(); }
  else if (fresh || !playing) { playing?.close(); playing = null; open(); }
  else if (playing instanceof Sketch && !engine) { playing.update(game); words(); }
  else open(looking >= 0 && game.pages[looking] ? looking : undefined);
}
export function openPage(k) {
  open(k);
  $("from-start").hidden = game.pages[k].kind === "start";
}
export function start() { if (game) { open(0); $("from-start").hidden = true; } }
export function history(canUndo, canRedo) { undo.disabled = !canUndo; redo.disabled = !canRedo; }
/* The care page, or no adult: nothing of the game is there until it is over. */
export function pause(on) {
  if (on === paused) return;
  paused = on;
  $("stage").hidden = on || !game;
  if (on) { opening++; playing?.close(); playing = null; drop(); } else open();
}
