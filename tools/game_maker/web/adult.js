// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The adult's page: every word a player will read on one sheet, what the model
 * wrote marked until somebody has read it, and what this computer keeps. */

import {$, h, PAGE, W, at, fill, forReading, pageName, partsOf, redraw, wrote} from "/common.js";
import {edit, gauge} from "/board.js";

const A = PAGE.adult;
let S = null;

/* [group, [[path, words]]] of everything a player reads. */
export function everyWord(game) {
  const line = (path, v) => ({path, text: String(v)});
  const inside = partsOf(game).filter(p => PAGE.parts[p]).flatMap(p => PAGE.parts[p].lists.flatMap(l => at(game, l.path).flatMap((x, i) => {
    const words = l.fields.filter(f => !f.of && f.min === undefined && !["picture", "place"].includes(f.kind)).flatMap(f => x[f.key] ?? []).map(v => v.say ?? v).filter(v => v !== "");
    return words.length && !l.says ? [line(`${l.path}/${i}`, words.join(" · "))] : [];
  })));
  return [
    [A.words.groups.names, PAGE.names.map(f => line(f.path, at(game, f.path)))],
    [A.words.groups.pages, game.pages.flatMap((p, k) => [...p.words.map((w, i) => line(`/pages/${k}/words/${i}`, forReading(w, game))), ...p.buttons.map((b, i) => line(`/pages/${k}/buttons/${i}`, b.label))].map(x => ({...x, on: pageName(game, p.kind)})))],
    [A.words.groups.parts, inside]
  ].filter(([, all]) => all.length);
}
export const unread = game => everyWord(game).flatMap(([, all]) => all).filter(x => wrote(game, x.path)?.by === "model").length;

const parts = {
  words() {
    const g = S.game, n = unread(g), ticked = new Set();
    return [h("p", {}, n ? [h("span", {class: "dot"}), " ", fill(A.words.count, {n})] : A.words.none), everyWord(g).map(([name, all]) => [h("h4", {}, name), h("ul", {class: "read"}, all.map(x => {
      const w = wrote(g, x.path), model = w?.by === "model";
      const tick = model && !ticked.has(w.key) ? (ticked.add(w.key), h("label", {}, h("input", {type: "checkbox", "data-key": w.key, onchange: () => edit([{set: "/written_by/" + w.key.replaceAll("/", "~1"), to: "model, read by an adult"}])}), A.words.tick)) : null;
      return h("li", {class: model ? "model" : null}, h("span", {}, model ? h("span", {class: "dot", role: "img", "aria-label": W.model}) : null, " ", x.text), w?.by.endsWith("adult") ? h("span", {class: "small muted"}, " ✓ " + A.words.read) : null, tick);
    }))]), n ? h("p", {class: "small muted", style: "margin-top:10px"}, A.words.later) : null];
  },
  plays: () => [h("p", {}, S.budget?.plays), gauge()],
  kept: () => h("dl", {class: "facts"}, A.kept.rows.flatMap(([a, b]) => [h("dt", {}, a), h("dd", {}, b)])),
  console: () => h("p", {}, A.console.text)
};
function draw() {
  redraw($("adult"), h("header", {}, h("div", {}, h("h2", {id: "adult-title"}, A.title), h("p", {class: "muted"}, A.lead)), h("button", {type: "button", class: "btn", "data-key": "close", onclick: () => $("adult").close()}, W.close)),
    h("div", {class: "sheet"}, A.order.map(k => h("section", {class: "box"}, h("h3", {}, A[k].title), parts[k]()))));
}
export function open() { draw(); $("adult").showModal(); }
export function update(s) { S = s; if ($("adult").open) draw(); }
