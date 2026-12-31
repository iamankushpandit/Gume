// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The adult's part: what waits to be read, beside the game the whole time, and
 * every word a player will read on one sheet, with what this computer keeps. */

import {$, h, PAGE, W, at, count, fill, forReading, pageName, partsOf, post, redraw, tell, unread, wrote} from "/common.js";
import {gauge, openAt} from "/board.js";

const A = PAGE.adult, T = PAGE.strip;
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

async function read(key, box) {
  const got = await post("/api/talk/read", {paths: [key]});
  if (got.refused) return tell(got.why);
  const n = unread(S.game).filter(k => k !== key).length;
  tell(n ? count(T.left, n) : T.all);
  setTimeout(() => (box.querySelector("input[type=checkbox]") || box.closest("[tabindex]") || box).focus({preventScroll: true}), 60);
}
const tick = (key, box) => h("label", {}, h("input", {type: "checkbox", "data-key": "read" + key, onchange: e => { e.target.disabled = true; read(key, $(box)); }}), T.tick);

/* The next few lines nobody has read, each to be ticked or changed right there. */
export function waiting(box) {
  const keys = unread(S.game), all = everyWord(S.game).flatMap(([, x]) => x);
  if (!keys.length) return null;
  const shown = keys.slice(0, T.most).map(k => [k, all.filter(x => wrote(S.game, x.path)?.key === k)]);
  return h("div", {class: "waiting"}, h("p", {}, h("span", {class: "dot"}), " ", count(T.waiting, keys.length)), h("ul", {}, shown.map(([k, lines]) =>
    h("li", {}, h("b", {}, lines.map(x => x.text).join(" · ") || String(at(S.game, k))), h("span", {class: "row"}, tick(k, box), h("button", {type: "button", class: "link", "data-key": "change" + k, onclick: () => openAt(k)}, T.change))))),
    keys.length > T.most ? h("p", {class: "small muted"}, fill(T.rest, {n: keys.length - T.most})) : null);
}
function strip() {
  $("strip-title").textContent = T.title;
  redraw($("worry"), S.worry ? h("div", {class: "waiting"}, h("p", {role: "status"}, T.worry), h("p", {}, "\u201c" + S.worry + "\u201d")) : null);
  redraw($("waiting"), S.state === "card" || !S.game ? null : waiting("waiting"));
  const n = S.needs;
  redraw($("here"), n ? h("div", {class: "needs"}, h("p", {}, n.why), S.fetching ? h("p", {role: "status"}, S.fetching) : null,
    h("button", {type: "button", class: "btn", "data-key": "needs", onclick: () => post("/api/voice/install")}, fill(T.fetch, {what: n.what, mb: Math.ceil(n.bytes / 1e6)}))) : null, h("p", {}, h("span", {class: "yes", "aria-hidden": "true"}, "✓"), " ", T.here), S.game ? h("button", {type: "button", class: "link", "data-key": "more", onclick: open}, T.more) : null,
    h("button", {type: "button", class: "link", "data-key": "leave", onclick: () => post("/api/adult", {adult: false}).then(() => dispatchEvent(new Event("no-adult")))}, T.leave));
}

const parts = {
  words() {
    const g = S.game, n = unread(g).length, ticked = new Set();
    return [h("p", {}, n ? [h("span", {class: "dot"}), " ", count(A.words.count, n)] : A.words.none), everyWord(g).map(([name, all]) => [h("h4", {}, name), h("ul", {class: "read"}, all.map(x => {
      const w = wrote(g, x.path), model = w?.by === "model";
      const box = model && !ticked.has(w.key) ? (ticked.add(w.key), tick(w.key, "adult")) : null;
      return h("li", {class: model ? "model" : null}, h("span", {}, model ? h("span", {class: "dot", role: "img", "aria-label": W.model}) : null, " ", x.text), w?.by.endsWith("adult") ? h("span", {class: "small muted"}, " ✓ " + A.words.read) : null, box);
    }))])];
  },
  plays: () => gauge(),
  kept: () => h("dl", {class: "facts"}, A.kept.rows.flatMap(([a, b]) => [h("dt", {}, a), h("dd", {}, b)])),
  console: () => h("p", {}, A.console.text)
};
function draw() {
  redraw($("adult"), h("header", {}, h("div", {}, h("h2", {id: "adult-title"}, A.title), h("p", {class: "muted"}, A.lead)), h("button", {type: "button", class: "btn", "data-key": "close", onclick: () => $("adult").close()}, W.close)),
    h("div", {class: "sheet"}, A.order.map(k => h("section", {class: "box"}, h("h3", {}, A[k].title), parts[k]()))));
}
export function open() { draw(); $("adult").showModal(); }
export function update(s) { S = s; strip(); if ($("adult").open) draw(); }
