// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The game on the page's stage, running apart from the page: a game that never
 * comes back stops this worker and nothing else, and the page ends it.
 *
 * In:  {open: {wasm, w, h, fonts, seed, keep, keys}}, {down|move: [x, y]},
 *      {up: 1}, {way: "left"}, {press: 1}, {ping: n}
 * Out: {here: 1} once, {frame, w, h, ring, said, played}, {stopped: "why"}, {pong: n} */
"use strict";
importScripts("/memory.js", "/console.js");
postMessage({here: 1});
const {Session, GameStopped, nextStop} = BrainoConsole;

let s = null, seed = 1, at = -1, drawn = -1, timer = 0, last = 0;

function show() {
  const stop = at >= 0 ? s.area.stops[Math.min(at, s.area.stops.length - 1)] : null;
  const px = s.area.rgba();
  postMessage({frame: px.buffer, w: s.area.w, h: s.area.h, said: s.said(),
               ring: stop ? [stop.x, stop.y, stop.w, stop.h, s.area.labelOf(stop)] : null,
               played: {seed, presses: s.presses, after: s.since}}, [px.buffer]);
}
function stop(e) {
  clearInterval(timer);
  if (s) show();
  s = null;
  if (!(e instanceof GameStopped)) e = {message: "The game could not be opened: " + (e && e.message || e)};
  postMessage({stopped: e.message});
}
function tick() {
  if (!s) return;
  // A busy computer calls this late: the frames that were missed are run, up to a few.
  const due = Math.min(5, Math.max(1, Math.round((performance.now() - last) / 20)));
  last = performance.now();
  try { s.run(due); } catch (e) { stop(e); return; }
  if (s.area.painted !== drawn) { drawn = s.area.painted; show(); }
}
onmessage = m => {
  const d = m.data;
  if (d.ping) { postMessage({pong: d.ping}); return; }
  if (d.open) {
    clearInterval(timer);
    seed = d.open.seed; at = d.open.keys ? 0 : -1; drawn = -1;
    try { s = new Session(new Uint8Array(d.open.wasm), d.open.w, d.open.h, d.open); }
    catch (e) { s = null; stop(e); return; }
    last = performance.now();
    timer = setInterval(tick, 20);
    return;
  }
  if (!s) return;
  if (d.down) { at = -1; s.down(d.down[0], d.down[1]); }
  else if (d.move) s.move(d.move[0], d.move[1]);
  else if (d.up) s.up();
  else if (d.way) { at = nextStop(s.area.stops, at, d.way); show(); }
  else if (d.press) {
    const stop = s.area.stops[Math.max(0, Math.min(at, s.area.stops.length - 1))];
    if (stop) { at = Math.max(at, 0); s.tapStop(stop); }
  }
};
