// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Putting the game on a card, and what to do at the console after that. */

import {$, h, PAGE, fill, post, redraw, unread} from "/common.js";
import {gauge} from "/board.js";
import {waiting} from "/adult.js";

const C = PAGE.card;
let S = null, cards = [], writing = false, done = "", why = "", timer = 0;

async function look() {
  try {
    const now = (await (await fetch("/api/cards")).json()).cards;
    if (JSON.stringify(now) !== JSON.stringify(cards)) { cards = now; draw(); }
  } catch { /* the page says so when it finds the server gone */ }
}
async function write(at) {
  writing = true; why = ""; draw();
  const got = await post("/api/card", {at, id: S.game.id});
  writing = false; got.refused ? why = got.why : done = got.at;
  draw();
}
function draw() {
  const wait = unread(S.game).length > 0;
  redraw($("card"), h("h2", {}, C.title), wait ? h("div", {id: "card-read"}, h("p", {id: "card-first"}, C.first), waiting("card")) : null, h("ol", {},
    h("li", {}, cards.length && !done ? cards.map(c => h("div", {class: "row"}, fill(C.found, {name: c.name}), h("button", {type: "button", class: "btn main", "data-key": "write", disabled: writing || wait, "aria-describedby": wait ? "card-first" : null, onclick: () => write(c.at)}, C.write))) : C.look),
    h("li", {role: "status"}, writing ? C.writing : done ? h("b", {}, fill(C.written, {at: done})) : fill(C.goes, {at: "apps/" + S.game.id}), why ? h("p", {class: "why"}, why) : null),
    h("li", {}, C.put), h("li", {}, fill(C.console, {title: S.game.title}))),
    gauge());
}
export function update(s) {
  const on = s.state === "card" && s.game;
  if (S && (S.version !== s.version || !on)) done = why = "";
  S = {...s};
  $("card").hidden = !on;
  clearInterval(timer);
  if (on) { draw(); look(); timer = setInterval(look, 2000); }
}
