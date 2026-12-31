// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The games made here before, on the first page: one is opened as it was left,
 * with every version it has. */

import {$, h, PAGE, fill, post, redraw, tell, untell} from "/common.js";

const G = PAGE.games;
let all = [], asked = false, every = false;

const day = when => new Date(when).toLocaleString("en-GB", {day: "numeric", month: "long", year: "numeric", hour: "2-digit", minute: "2-digit"});
async function open(at) {
  const got = await post("/api/talk/start", {game: at});
  if (got.refused) tell(got.why);
  else setTimeout(() => $("talk").focus({preventScroll: true}), 60);
}
function draw() {
  $("games").hidden = !all.length;
  if (!all.length) return;
  const shown = every ? all : all.slice(0, G.most);
  redraw($("games"), h("h2", {id: "games-title"}, G.title), h("ul", {}, shown.map(g => h("li", {}, h("button", {type: "button", class: "kept", "data-key": g.at, onclick: () => open(g.at)},
    h("b", {}, g.title), h("span", {class: "small muted"}, `${PAGE.part_names[g.part] || ""}, ${day(g.changed)}`))))),
    shown.length < all.length ? h("button", {type: "button", class: "btn", "data-key": "every", onclick: () => { every = true; draw(); $("games").querySelectorAll(".kept")[G.most].focus(); }}, fill(G.every, {n: all.length})) : null);
}
export async function update(s) {
  if (s.state !== "welcome") { if (asked) untell(); asked = every = false; $("games").hidden = true; return; }
  if (asked) return;
  asked = true;
  try { all = (await (await fetch("/api/games")).json()).games || []; } catch { all = []; }
  if (asked) draw();
}
