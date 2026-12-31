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

setColours(PAGE.colours);
export {drawPicture};

/* A small moving or still picture of a game. Returns what has to be closed. */
export function preview(canvas, game, options) {
  canvas.width = 320; canvas.height = 210;
  return new Sketch(canvas, game, 320, 210, options);
}
export function picture(game, name, size = 48) {
  const c = h("canvas", {width: size, height: size, "aria-hidden": "true"});
  drawPicture(c.getContext("2d"), game, name, 0, 0, size);
  return c;
}

let shape = PAGE.shapes[0], game = null, playing = null, screen, canvas, bar, said, hint, undo, redo, finger;

export function setup({onUndo, onRedo}) {
  const pickShape = h("select", {"aria-label": W.stage_on, onchange: e => { shape = PAGE.shapes.find(s => s.key === e.target.value); open(); }},
    PAGE.shapes.map(s => h("option", {value: s.key}, s.name)));
  undo = h("button", {type: "button", class: "btn", onclick: onUndo}, W.undo);
  redo = h("button", {type: "button", class: "btn", onclick: onRedo}, W.redo);
  canvas = h("canvas", {"aria-hidden": "true"});
  screen = h("div", {class: "screen", tabindex: "0", role: "application", "aria-label": W.stage_keys, "aria-describedby": "stage-said"}, canvas);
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
    screen.setPointerCapture(e.pointerId); e.preventDefault(); screen.focus({preventScroll: true});
    playing.ring = null; playing.down(...at(e));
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
    playing.ring = finger;
    if (playing.finger.down) playing.drag(...finger); else playing.down(...finger);
    moving = requestAnimationFrame(step);
  };
  screen.addEventListener("keydown", e => {
    if (!playing || dimmed()) return;
    if (ways[e.key]) {
      e.preventDefault(); held.add(e.key);
      if (!moving) { const p = playing.player; if (p && !playing.ring) finger = [p.x, p.y]; step(); }
    } else if ((e.key === "Enter" || e.key === " ") && !e.repeat) {
      e.preventDefault();
      if (!playing.enter()) { playing.down(...finger); setTimeout(() => playing?.up(), 80); }
    }
  });
  screen.addEventListener("keyup", e => { if (held.delete(e.key) && !held.size) playing?.up(); });
  screen.addEventListener("blur", () => { held.clear(); playing?.up(); });
  addEventListener("resize", () => { if (game && !$("stage").hidden) fit(); });
  let before = "";
  setInterval(() => {                    // what is on the screen, for somebody who cannot see it
    const now = playing && !playing.closed ? W.stage_says + ": " + playing.said().join(". ") : "";
    if (now !== before) said.textContent = before = now;
  }, 1000);
}

const dimmed = () => (shape.lacks || []).includes(game?.trace ? "drawing" : game?.move?.steer === "follow finger" ? "dragging" : "");

function fit() {
  const wide = matchMedia("(min-width:900px)").matches, room = $("stage").clientWidth - (wide ? 46 : 24);
  const tall = innerHeight * (wide ? .5 : .33) - 20;
  const k = Math.min(room / shape.w, tall / (shape.h + shape.bar), 3);
  Object.assign(screen.style, {width: shape.w * k + "px", height: shape.h * k + "px"});
  Object.assign(bar.style, {height: shape.bar * k + "px", fontSize: shape.bar * k * .5 + "px"});
  playing?.fit();
  // What is scrolled to must not land under the game, which stays at the top on a phone.
  document.documentElement.style.scrollPaddingTop = wide ? "" : $("stage").offsetHeight + 60 + "px";
}
function open(page) {
  playing?.close();
  if (!game) return;
  fit();
  playing = new Sketch(canvas, game, shape.w, shape.h, {page: page ?? (playing ? playing.at : game.pages.findIndex(p => p.kind === "play"))});
  finger = [shape.w / 2, shape.h * .7];
  words();
}
function words() {
  bar.textContent = game.title;
  const no = dimmed();
  screen.parentElement.classList.toggle("dim", !!no);
  hint.textContent = no ? PAGE.keys_only : PAGE.hints[game.trace ? "trace" : game.move?.steer] || "";
}

/* A version of the game. A new talk opens it; a change goes on from where it was. */
export function show(next, fresh) {
  const same = game && next && game.id === next.id && !fresh;
  game = next;
  $("stage").hidden = !game;
  if (!game) { playing?.close(); playing = null; return; }
  if (!same || !playing) { playing?.close(); playing = null; open(); }
  else { playing.update(game); words(); }
}
export function openPage(k) {
  open(k);
  const still = game.pages[k].kind !== "play" && game.pages[k].kind !== "start";
  if (still) playing.sample();
  $("from-start").hidden = !still;
}
export function start() { if (game) { open(0); $("from-start").hidden = true; } }
export function history(canUndo, canRedo) { undo.disabled = !canUndo; redo.disabled = !canRedo; }
export function pause(on) { if (on) { playing?.close(); } else if (playing?.closed) open(); }
