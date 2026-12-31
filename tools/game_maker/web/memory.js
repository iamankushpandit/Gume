// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Holds a game to the memory a console gives it.
 *
 * WebAssembly hands out memory in pages of 64 KB, and a browser gives a game
 * the whole page. A console gives it what the game said it uses (__heap_base,
 * up to the next 1 KB, WasmApp::load()), so an index past the end of the last
 * array is quiet in a browser and ends the game on a console. fence() rewrites
 * the game before it is opened: every place it reads or writes is looked at
 * first, and one past its own memory ends the game as the console would. */
"use strict";
(function (root) {

const PAGE = 65536;

function leb(n) {                       // unsigned
  const out = [];
  do { const b = n % 128; n = Math.floor(n / 128); out.push(n ? b | 128 : b); } while (n);
  return out;
}
function sleb(n) {                      // signed, 32 bits
  const out = [];
  for (;;) {
    const b = n & 127;
    n >>= 7;
    if ((n === 0 && !(b & 64)) || (n === -1 && b & 64)) { out.push(b); return out; }
    out.push(b | 128);
  }
}
const vec = rows => leb(rows.length).concat(...rows);

class Reader {
  constructor(d, at) { this.d = d; this.at = at; }
  byte() {
    if (this.at >= this.d.length) throw new Error("the file ends too soon");
    return this.d[this.at++];
  }
  leb() {
    let n = 0, m = 1, b;
    do { b = this.byte(); n += (b & 127) * m; m *= 128; } while (b & 128);
    return n;
  }
  signed() {
    let n = 0, s = 0, b;
    do { b = this.byte(); n |= (b & 127) << s; s += 7; } while (b & 128);
    return s < 32 && b & 64 ? n | -1 << s : n;
  }
  skip(n) { this.at += n; }
}

function limits(r) { const more = r.byte() & 1; r.leb(); if (more) r.leb(); }

/* Bytes read or written by each instruction from i32.load (0x28) to
 * i64.store32 (0x3E), and what kind of value a store takes. */
const WIDTH = [4, 8, 4, 8, 1, 1, 2, 2, 1, 1, 2, 2, 4, 4, 4, 8, 4, 8, 1, 2, 1, 2, 4];
const I32 = 0x7F, STORES = {0x36: I32, 0x37: 0x7E, 0x38: 0x7D, 0x39: 0x7C, 0x3A: I32, 0x3B: I32, 0x3C: 0x7E, 0x3D: 0x7E, 0x3E: 0x7E};

function sections(d) {
  const out = [], r = new Reader(d, 8);
  while (r.at < d.length) {
    const id = r.byte(), size = r.leb();
    if (r.at + size > d.length) throw new Error("the file ends too soon");
    if (id) out.push({id, from: r.at, to: r.at + size});
    r.skip(size);
  }
  return out;
}

/* {bytes: the game with its fence, limit: the bytes of memory it has}. */
function fence(bytes) {
  const d = new Uint8Array(bytes), parts = sections(d), part = id => parts.find(p => p.id === id);
  const open = id => { const p = part(id); return p ? new Reader(d, p.from) : null; };
  let r, imported = 0, importedGlobals = 0, heap = -1;
  if ((r = open(2))) for (let n = r.leb(); n--;) {
    r.skip(r.leb()); r.skip(r.leb());
    const kind = r.byte();
    if (kind === 0) { imported++; r.leb(); }
    else if (kind === 1) { r.byte(); limits(r); }
    else if (kind === 2) limits(r);
    else { importedGlobals++; r.skip(2); }
  }
  if ((r = open(7))) for (let n = r.leb(); n--;) {
    const long = r.leb(), name = String.fromCharCode(...d.subarray(r.at, r.at + long));
    r.skip(long);
    const kind = r.byte(), index = r.leb();
    if (kind === 3 && name === "__heap_base") heap = index - importedGlobals;
  }
  let limit = PAGE;
  if (heap >= 0 && (r = open(6))) for (let n = r.leb(), i = 0; i < n; i++) {
    r.skip(2);
    const op = r.byte(), value = op === 0x41 || op === 0x42 || op === 0x23 ? r.signed() : r.skip(op === 0x43 ? 4 : 8);
    if (r.byte() !== 0x0B) break;
    if (i === heap && op === 0x41) limit = Math.min(PAGE, value + 1023 & ~1023);
  }
  if (!part(10) || !part(1) || !part(3)) return {bytes: d, limit};

  // What is added goes after what is there, so no number the game uses moves.
  r = open(1);
  const typesHad = r.leb(), typesAt = r.at, types = [];
  r = open(3);
  const funcsHad = r.leb(), funcsAt = r.at, funcs = [], bodies = [], made = new Map();
  const type = (args, rets) => {
    const row = [0x60, ...vec(args.map(a => [a])), ...vec(rets.map(a => [a]))], had = types.findIndex(t => t.join() === row.join());
    return typesHad + (had >= 0 ? had : types.push(row) - 1);
  };
  const add = (key, args, rets, code) => {
    if (!made.has(key)) {
      made.set(key, imported + funcsHad + bodies.length);
      funcs.push(leb(type(args, rets)));
      const body = [0, ...code, 0x0B];
      bodies.push([...leb(body.length), ...body]);
    }
    return made.get(key);
  };
  const get = n => [0x20, n], number = n => [0x41, ...sleb(n)];
  // (place, length) -> place. A place outside ends the game the way the
  // browser's own end of memory does: by reading past it.
  const look = add("look", [I32, I32], [I32], [
    ...get(1), ...number(limit), 0x4B, ...get(0), ...number(limit), ...get(1), 0x6B, 0x4B, 0x72,
    0x04, 0x40, ...number(-1), 0x28, 2, 0, 0x1A, 0x0B, ...get(0)]);
  const seen = [0x10, ...leb(look)];

  const old = [];
  r = open(10);
  for (let n = r.leb(); n--;) {
    const size = r.leb(), end = r.at + size, out = [];
    let from = r.at;
    const upTo = at => { for (let i = from; i < at; i++) out.push(d[i]); };
    for (let k = r.leb(); k--;) { r.leb(); r.byte(); }
    while (r.at < end) {
      const at = r.at, op = r.byte();
      if (op >= 0x28 && op <= 0x3E) {
        const align = r.leb(), offset = r.leb(), far = Math.min(offset + WIDTH[op - 0x28], PAGE + 1);
        upTo(at);
        if (STORES[op]) {
          const same = [op, ...leb(align), ...leb(offset)];
          out.push(0x10, ...leb(add(same.join(), [I32, STORES[op]], [], [...get(0), ...number(far), ...seen, ...get(1), ...same])));
          from = r.at;
        } else { out.push(...number(far), ...seen); from = at; }
      }
      else if (op === 0x02 || op === 0x03 || op === 0x04) { if (d[r.at] === 0x40 || d[r.at] >= 0x7C && d[r.at] <= 0x7F) r.byte(); else r.leb(); }
      else if (op === 0x0E) for (let k = r.leb() + 1; k--;) r.leb();
      else if (op === 0x11) { r.leb(); r.leb(); }
      else if (op === 0x0C || op === 0x0D || op === 0x10 || op >= 0x20 && op <= 0x24 || op === 0x41 || op === 0x42) r.leb();
      else if (op === 0x3F || op === 0x40) r.byte();
      else if (op === 0x43) r.skip(4);
      else if (op === 0x44) r.skip(8);
      else if (op === 0xFC) {
        const sub = r.leb();
        for (let k = {8: 2, 9: 1, 10: 2, 11: 1}[sub] || 0; k--;) r.leb();
        if (sub === 10 || sub === 11) {
          const both = sub === 10 ? [...get(1), ...get(2), ...seen] : get(1);
          upTo(at);
          out.push(0x10, ...leb(add("many" + sub, [I32, I32, I32], [],
            [...get(0), ...get(2), ...seen, ...both, ...get(2), 0xFC, sub, 0, ...(sub === 10 ? [0] : [])])));
          from = r.at;
        }
      }
      else if (!(op <= 0x01 || op === 0x05 || op === 0x0B || op === 0x0F || op === 0x1A || op === 0x1B || op >= 0x45 && op <= 0xC4))
        throw new Error("it has an instruction no console knows");
    }
    upTo(end);
    old.push(leb(out.length), out);
  }

  const chunks = [d.subarray(0, 8)];
  const put = (id, ...rows) => { chunks.push([id, ...leb(rows.reduce((n, x) => n + x.length, 0))], ...rows); };
  for (const p of parts) {
    if (p.id === 1) put(1, leb(typesHad + types.length), d.subarray(typesAt, p.to), [].concat(...types));
    else if (p.id === 3) put(3, leb(funcsHad + funcs.length), d.subarray(funcsAt, p.to), [].concat(...funcs));
    else if (p.id === 10) put(10, leb(funcsHad + bodies.length), ...old, ...bodies);
    else put(p.id, d.subarray(p.from, p.to));
  }
  const whole = new Uint8Array(chunks.reduce((n, c) => n + c.length, 0));
  let at = 0;
  for (const c of chunks) { whole.set(c, at); at += c.length; }
  return {bytes: whole, limit};
}

root.BrainoMemory = {fence};
if (typeof module !== "undefined" && module.exports) module.exports = root.BrainoMemory;
})(typeof globalThis !== "undefined" ? globalThis : this);
