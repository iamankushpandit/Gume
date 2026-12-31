// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Somebody is hurt or afraid: the words, and who to call. This page has to come
 * up whatever is missing from what it is given: a country may lack its
 * emergency number, or its lines, and then what there is is shown. */

import {h, W} from "/common.js";

const number = (name, n, more) => h("li", {}, n ? h("b", {}, n) : null, " ", name, more ? h("span", {class: "small muted"}, " " + more) : null);

export function helped(care, country, choose, go) {
  const all = care.services || [], here = all.find(x => x.code === country);
  const elsewhere = care.elsewhere ? h("li", {}, care.elsewhere) : null;
  return [care.strip ? h("p", {class: "small muted"}, care.strip) : null, (care.lines || []).map(t => h("p", {class: "words"}, t)),
    all.length ? h("label", {class: "field"}, h("span", {}, W.country), h("select", {"data-key": "country", onchange: e => choose(e.target.value)}, h("option", {value: ""}, W.country_none), all.map(x => h("option", {value: x.code, selected: x.code === country}, x.name)))) : null,
    h("ul", {class: "numbers"}, here?.emergency?.number ? number(W.emergency, here.emergency.number, here.emergency.note) : here ? h("li", {}, W.emergency_none) : elsewhere,
      (here?.lines || []).map(l => number(l.name, l.number, [l.for, l.hours].filter(Boolean).join(", ")))),
    h("button", {type: "button", class: "btn", "data-key": "go-on", onclick: go}, care.button || W.go_on)];
}
