// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The console in the page: a frame with a whole Braino in it (console-frame.js),
 * on the shape that is chosen, playing the game.wasm that goes on the card.
 *
 * It takes a few seconds to start, so the game alone (player.js) is there
 * first, and the console takes its place as it comes up. It cannot say in
 * words what is on its screen, so somebody at a keyboard keeps the game alone,
 * which can. */

import {h, W} from "/common.js";

let here = null;                         // whether this maker has a console at all
export const possible = () => here ??= !globalThis.crossOriginIsolated ? Promise.resolve(false)
  : fetch("/console").then(r => r.json()).then(d => d.here, () => false);

export class Console {
  /* on: {ready(), gone(), keys()} */
  constructor(parent, shape, game, from, on) {
    Object.assign(this, {on, from, ready: false, closed: false});
    const q = new URLSearchParams({id: game.id, from, w: shape.w, h: shape.h + shape.bar, drag: +(!!game.trace || game.move?.steer === "follow finger")});
    this.el = h("iframe", {class: "console", src: "/console.html?" + q, title: W.stage_keys, hidden: true});
    this.heard = e => {
      if (e.source !== this.el.contentWindow || e.origin !== location.origin) return;
      const what = e.data.console;
      // A game asked for before the frame could hear was not heard: it is asked for again.
      if (what === "running" && e.data.from !== this.from) this.play(this.from);
      else if (what === "running") { this.ready = true; on.ready(); }
      else if (what === "keys") on.keys();
      else if (what === "failed") { this.close(); on.gone(); }
    };
    addEventListener("message", this.heard);
    parent.append(this.el);
  }
  /* Another version of the game, or the same from its beginning. */
  play(from) {
    this.ready = false; this.from = from;
    this.el.contentWindow.postMessage({play: from}, location.origin);
  }
  show(on) { this.el.hidden = !on; }
  close() {
    if (this.closed) return;
    this.closed = true; removeEventListener("message", this.heard); this.el.remove();
  }
}
