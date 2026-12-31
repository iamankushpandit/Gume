// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The first screen: an adult says to be one, to be there and to stay. Until then
 * the server answers nothing else, so this page has nothing to show. */

import {$, h, PAGE, post, redraw} from "/common.js";

const G = PAGE.gate;

export const shut = () => { $("gate").hidden = true; $("gate").replaceChildren(); };

/* `again`: it was said before, and nobody has touched the page for long. */
export function open(again, then) {
  const el = $("gate"), said = {};
  const start = h("button", {type: "submit", class: "btn main", disabled: true, "aria-describedby": "gate-both"}, again ? G.again : G.start);
  const both = h("p", {class: "small muted", id: "gate-both"}, G.both);
  const box = key => h("label", {}, h("input", {type: "checkbox", "data-key": key, onchange: e => {
    said[key] = e.target.checked; start.disabled = !(said.adult && said.staying); both.hidden = !start.disabled;
  }}), G[key]);
  el.hidden = false;
  redraw(el, h("h2", {id: "gate-title"}, again ? G.rested : G.title), h("p", {}, again ? G.rested_lead : G.lead),
    again ? null : h("ul", {}, G.facts.map(f => h("li", {}, f))),
    h("form", {style: "display:grid;gap:10px", onsubmit: async e => {
      e.preventDefault(); start.disabled = true;
      await post("/api/adult", {adult: said.adult === true, staying: said.staying === true});
      then();
    }}, box("adult"), box("staying"), h("div", {class: "row"}, start, h("button", {type: "button", class: "btn", onclick: () => nobody(again, then)}, G.nobody)), both),
    h("p", {class: "small muted", style: "font-size:14px"}, G.honest));
  el.focus({preventScroll: true}); scrollTo(0, 0);
}
function nobody(again, then) {
  redraw($("gate"), h("h2", {id: "gate-title"}, G.fetch), h("div", {}, h("button", {type: "button", class: "btn", onclick: () => open(again, then)}, G.came)));
  $("gate").focus();
}
