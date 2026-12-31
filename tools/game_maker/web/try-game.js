// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Opens a game on every shape of console in the maker's own player and presses
 * it: node try-game.js < job.json, one line of JSON back for each shape.
 *
 * tools/game_maker/player.py writes the job, reads the lines and ends this
 * program when a game does not come back; the line that is missing says where.
 *
 * job: {wasm, fonts (a file or null), shapes: [{key, w, h, how, picture}],
 *       checks: [{say, seed, presses, after, sees}]}. `how` is "touch" or
 * "keys"; `picture` is where its PNG goes, or null. */
"use strict";
const fs = require("fs");
const zlib = require("zlib");
const {Session, GameStopped, nextStop, replay} = require("./console.js");

const PRESSES = 14, AFTER_PRESS = 45;
/* How long one call may think here, in the processor's own time, so that a
 * busy computer does not blame a game. A console ends a call at three seconds
 * and is many times slower than any computer this runs on. */
const HELD_TO = {callMs: 1000, clock: () => { const u = process.cpuUsage(); return (u.user + u.system) / 1000; }};

function crc(buf) {
  let c = ~0;
  for (const b of buf) { c ^= b; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xEDB88320 : 0); }
  return ~c >>> 0;
}
function png(area) {
  const px = area.rgba(), raw = Buffer.alloc((area.w * 3 + 1) * area.h);
  for (let y = 0, o = 0, i = 0; y < area.h; y++) {
    raw[o++] = 0;
    for (let x = 0; x < area.w; x++, i += 4) { raw[o++] = px[i]; raw[o++] = px[i + 1]; raw[o++] = px[i + 2]; }
  }
  const part = (name, body) => {
    const head = Buffer.alloc(4), tail = Buffer.alloc(4), named = Buffer.concat([Buffer.from(name), body]);
    head.writeUInt32BE(body.length); tail.writeUInt32BE(crc(named));
    return Buffer.concat([head, named, tail]);
  };
  const size = Buffer.alloc(13);
  size.writeUInt32BE(area.w, 0); size.writeUInt32BE(area.h, 4); size[8] = 8; size[9] = 2;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), part("IHDR", size),
                        part("IDAT", zlib.deflateSync(raw)), part("IEND", Buffer.alloc(0))]);
}

const blank = area => area.px.every(c => c === area.px[0]);
const spot = s => [s.x, s.y, s.w, s.h].join();
const look = s => {
  const px = s.area.px;
  let h = 0;
  for (let i = 0; i < px.length; i++) h = Math.imul(h ^ px[i], 16777619) + 1 | 0;
  return s.area.stops.map(spot).join(";") + s.said().join("|") + h;
};

/* The stops the arrows can get to from the first one, by the console's rule. */
function reached(stops) {
  const seen = new Set(stops.length ? [0] : []), todo = [...seen];
  while (todo.length) {
    const at = todo.pop();
    for (const way of ["left", "right", "up", "down"]) {
      const to = nextStop(stops, at, way);
      if (to >= 0 && !seen.has(to)) { seen.add(to); todo.push(to); }
    }
  }
  return seen;
}

function tryShape(bytes, shape, fonts, out) {
  const s = new Session(bytes, shape.w, shape.h, {fonts, seed: 7, ...HELD_TO});
  s.run(20);
  if (!s.area.painted || blank(s.area)) out.problems.push("The screen stays empty.");
  const times = new Map(), lost = new Set();
  for (let n = 0; n < PRESSES && s.area.stops.length; n++) {
    const stops = s.area.stops, can = reached(stops);
    if (shape.how === "keys") stops.forEach((b, i) => { if (!can.has(i)) lost.add(s.area.labelOf(b) || "one of the buttons"); });
    const free = stops.filter((b, i) => shape.how !== "keys" || can.has(i));
    const pick = free.reduce((a, b) => (times.get(spot(b)) || 0) < (times.get(spot(a)) || 0) ? b : a);
    times.set(spot(pick), (times.get(spot(pick)) || 0) + 1);
    const before = look(s);
    s.tapStop(pick);
    let answered = false;
    for (let f = 0; f < AFTER_PRESS; f++) { s.run(1); if (f % 5 === 4 && look(s) !== before) answered = true; }
    out.presses++;
    if (answered) out.answered++;
    if (n === 1 && shape.picture) out.shot = png(s.area);     // in the middle of play, not the first screen
  }
  if (lost.size) out.problems.push("The arrows cannot get to " + [...lost].map(w => w === "one of the buttons" ? w : '"' + w + '"').join(", ") + ".");
  if (shape.how === "touch")
    for (let i = 0; i < 9; i++) {
      const before = look(s);
      s.tap(shape.w * (1 + 2 * (i % 3)) / 6 | 0, shape.h * (1 + 2 * Math.floor(i / 3)) / 6 | 0);
      s.run(20);
      if (!out.presses && look(s) !== before) out.anywhere = true;
    }
  if (shape.how === "touch" && !out.presses && !out.anywhere) {        // a game that is drawn in
    const before = look(s);
    s.down(shape.w / 4 | 0, shape.h / 3 | 0);
    for (let i = 1; i <= 10; i++) { s.move(shape.w * (5 + i) / 20 | 0, shape.h / 3 + shape.h * i / 40 | 0); s.run(2); }
    s.up();
    s.run(20);
    out.anywhere = look(s) !== before;
  }
  if (!out.presses && !out.anywhere) out.problems.push("There is nothing to press.");
  else if (!out.presses && shape.how === "keys") out.problems.push("Nothing on the screen is a button, so the arrows have nowhere to go.");
  else if (out.presses && !out.answered) out.problems.push("Nothing happens when a button is pressed.");
  if (s.area.cut.length) out.problems.push("Past the edge of the screen: " + s.area.cut.join(", ") + ".");
  if (s.game.lost) out.problems.push("The game saved more than a console keeps, so it is not kept: four places of 512 bytes.");
  if (shape.picture) fs.writeFileSync(shape.picture, out.shot || png(s.area));
  s.game.wake();
  s.run(50);
}

const job = JSON.parse(fs.readFileSync(0, "utf8"));
const bytes = fs.readFileSync(job.wasm);
const fonts = job.fonts ? JSON.parse(fs.readFileSync(job.fonts, "utf8")) : null;
const say = o => fs.writeSync(1, JSON.stringify(o) + "\n");
const words = e => {
  if (e instanceof GameStopped) return e.kind === "home" ? null : e.message;
  throw e;
};
for (const shape of job.shapes) {
  const out = {key: shape.key, presses: 0, answered: 0, problems: []};
  say({start: shape.key});
  try { tryShape(bytes, shape, fonts, out); } catch (e) { const w = words(e); if (w) out.problems.unshift(w); }
  delete out.shot;
  say(out);
}
(job.checks || []).forEach((check, i) => {
  let why;
  const shape = job.shapes[0];
  say({start: "check"});
  try { why = replay(new Session(bytes, shape.w, shape.h, {fonts, seed: check.seed, ...HELD_TO}), check); } catch (e) { why = words(e) || "The game went back to the home screen."; }
  say({check: i, why});
});
