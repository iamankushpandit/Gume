// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The storyboard: every screen as a real picture, and everything in the game
 * as something to press and change. What there is to change, and in what
 * words, is in page.json. */

import {$, h, PAGE, W, at, dot, fill, forTyping, fromTyping, pageName, partsOf, post, redraw, tell} from "/common.js";
import {openPage, picture, preview} from "/stage.js";
import {LIBRARY} from "/replay/sketch.js";

let game = null, versions = [], now = 0, state = "", budget = null, open = null, fresh = new Set(), said = "", instead = [];

/* ---- changing something ---- */

export async function edit(edits, back) {
  const got = await post("/api/talk/edit", {edits});
  if (got.refused) {
    // What the rules would take in its place is one press away.
    said = got.why; instead = got.fix || [];
    if (open) draw(); else tell(got.why, instead.length ? fixing() : null);
    return false;
  }
  open = null; said = "";
  told = got.version; focusNext = back; more = edits.some(e => e.set === "/move/steer");
  saved();                               // the version itself may have come first
  return true;
}
/* Opens what a line of the adult's strip is about. On the card page the whole
 * game is not shown, so the page goes back to it first. */
let wanted = null;
export function openAt(path) {
  wanted = path.replace(/^(\/pages\/\d+).*/, "$1").replace(/^(\/\w+\/(?:items|things|pairs|scenes|bins)\/\d+).*/, "$1");
  if ($("adult").open) $("adult").close();
  if (state === "card") post("/api/talk/press", {what: "back"}); else reach();
}
function reach() {
  const el = wanted && !$("board").hidden && $("board").querySelector(`[data-key="${CSS.escape(wanted)}"]`);
  if (!el) return;
  wanted = null;
  if (el.getAttribute("aria-expanded") !== "true") el.click();
  ($("board").querySelector(".edit") || el).scrollIntoView({block: "center"});
}
let told = 0, focusNext = null, more = false;
const undoButton = () => h("button", {type: "button", class: "btn", onclick: () => post("/api/talk/undo")}, W.undo);

const fixing = () => { const by = instead; return h("button", {type: "button", class: "btn", "data-key": "instead", onclick: () => edit(by)}, W.instead); };

/* One control for one value. `of` is a choice, min and max a slider, the rest words. */
function control(f, value, change) {
  const key = f.path || f.key;
  if (f.of) return h("select", {"data-key": key, "aria-label": f.label, onchange: e => change(f.of[e.target.selectedIndex][0])},
    f.of.map(([v, words]) => h("option", {selected: v === value}, words)));
  if (f.max && f.min !== undefined) {
    const words = v => v === 0 && f.zero || v + (f.unit || "");
    const out = h("output", {}, words(value));
    return [out, h("input", {type: "range", "data-key": key, "aria-label": f.label, min: f.min, max: f.max, step: f.step || 1, value, "aria-valuetext": words(value),
      oninput: e => { out.textContent = words(+e.target.value); e.target.setAttribute("aria-valuetext", out.textContent); }, onchange: e => change(+e.target.value)})];
  }
  return h(f.long ? "textarea" : "input", {type: f.long ? null : "text", "data-key": key, "aria-label": f.label, maxlength: f.max, value: value ?? "", oninput: e => change(e.target.value)});
}
const setting = f => h("div", {class: "set"}, h("span", {"aria-hidden": "true"}, f.label), control(f, at(game, f.path), v => edit([{set: f.path, to: v}], f.path)));

/* What a press opened, right under what was pressed. */
function panel(name, body, save) {
  return h("form", {class: "edit", "aria-label": name, onsubmit: e => { e.preventDefault(); save?.(); }, onkeydown: e => { if (e.key === "Escape") { e.stopPropagation(); shut(); } }},
    body, said ? h("p", {class: "why", role: "alert"}, said, instead.length ? [" ", fixing()] : null) : null);
}
function shut() { const key = open?.key; open = null; said = ""; instead = []; draw(); $("board").querySelector(`[data-key="${CSS.escape(key || "")}"]`)?.focus(); }
function toggle(key, draft) {
  if (open?.key === key) return shut();
  open = {key, draft: structuredClone(draft)}; said = ""; instead = [];
  draw();
  $("board").querySelector(".edit :is(input,textarea,select,button)")?.focus();
}
const closing = () => h("button", {type: "button", class: "btn", onclick: shut}, W.close);
const saving = () => h("button", {type: "submit", class: "btn main"}, W.save);

/* ---- pictures ---- */

function pictureField(f, d) {
  const name = d[f.key];
  return h("div", {class: "field"}, h("span", {}, f.label),
    h("button", {type: "button", class: "btn", "data-key": "pic-" + f.key, "aria-expanded": String(open.pic === f.key), onclick: () => { open.pic = open.pic === f.key ? null : f.key; open.paint = null; draw(); }},
      name ? [picture(open.pictures ? {pictures: {...game.pictures, ...open.pictures}} : game, name, 32), nice(name)] : W.none));
}
const nice = name => name.replaceAll("_", " ");
function library(f, d) {
  if (open.paint) return painter(f, d);
  const use = name => { name ? d[f.key] = name : delete d[f.key]; open.pic = null; if (name && !game.pictures[name] && !open.pictures?.[name]) (open.pictures ||= {})[name] = {library: name}; draw(); };
  const drawn = Object.keys(game.pictures).filter(n => game.pictures[n].grid);
  const all = [...drawn, ...Object.keys(LIBRARY)], box = h("div", {class: "library"}), none = h("p", {class: "muted", role: "status"});
  const find = text => {
    const w = text.trim().toLowerCase(), first = n => nice(n).startsWith(w) ? 0 : 1;
    const got = all.filter(n => [nice(n), ...(LIBRARY[n]?.words || [])].some(x => x.toLowerCase().includes(w))).sort((a, b) => w ? first(a) - first(b) : 0);
    box.replaceChildren(...got.map(n => h("button", {type: "button", "aria-pressed": String(n === d[f.key]), onclick: () => use(n)}, picture(game, n, 44), nice(n))));
    none.textContent = got.length ? "" : W.no_such;
  };
  find("");
  return h("div", {class: "wide"}, h("label", {class: "field"}, h("span", {}, W.pictures), h("input", {type: "search", "data-key": "find", maxlength: 20, placeholder: W.find, oninput: e => find(e.target.value), onkeydown: e => { if (e.key === "Enter") e.preventDefault(); }})), box, none,
    h("div", {class: "row"}, h("button", {type: "button", class: "btn", onclick: () => { open.paint = {rows: gridOf(d[f.key]), ink: "3", x: 0, y: 0}; draw(); }}, W.draw),
      f.may ? h("button", {type: "button", class: "btn", onclick: () => use(null)}, W.no_picture) : null));
}
function gridOf(name) {
  const has = game.pictures[name], rows = has?.grid || LIBRARY[has?.library || name]?.grid;
  return (rows || Array(16).fill(".".repeat(16))).map(r => [...r]);
}
/* A picture of 16 by 16 squares, drawn with a finger, a mouse or the keys. */
function painter(f, d) {
  const p = open.paint, c = h("canvas", {width: 288, height: 288, tabindex: "0", role: "application", "aria-label": W.draw_help, "data-key": "paint"}), g = c.getContext("2d");
  const hex = n => PAGE.colours[parseInt(n, 16)].hex;
  const show = () => {
    for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) {
      const v = p.rows[y][x];
      g.fillStyle = v === "." ? ((x + y) % 2 ? "#20254d" : "#161a3a") : hex(v); g.fillRect(x * 18, y * 18, 18, 18);
    }
    g.strokeStyle = "#fff"; g.lineWidth = 2; g.strokeRect(p.x * 18 + 1, p.y * 18 + 1, 16, 16);
  };
  const dab = () => { p.rows[p.y][p.x] = p.ink; show(); };
  const to = e => { const r = c.getBoundingClientRect(); p.x = Math.max(0, Math.min(15, Math.floor((e.clientX - r.left) / r.width * 16))); p.y = Math.max(0, Math.min(15, Math.floor((e.clientY - r.top) / r.height * 16))); dab(); };
  c.onpointerdown = e => { c.setPointerCapture(e.pointerId); to(e); };
  c.onpointermove = e => { if (e.buttons) to(e); };
  c.onkeydown = e => {
    const w = {ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1]}[e.key];
    if (w) { p.x = Math.max(0, Math.min(15, p.x + w[0])); p.y = Math.max(0, Math.min(15, p.y + w[1])); show(); } else if (e.key === " ") dab(); else return;
    e.preventDefault();
  };
  show();
  const use = () => {
    let n = 1;
    while (game.pictures["drawing" + n]) n++;
    d[f.key] = "drawing" + n; (open.pictures ||= {})["drawing" + n] = {grid: p.rows.map(r => r.join(""))};
    open.paint = open.pic = null; draw();
  };
  return h("div", {class: "wide"}, h("p", {class: "small muted"}, W.draw_help), h("div", {class: "paint"}, c, h("div", {},
    swatches(W.draw, PAGE.colours.slice(1).map((x, i) => [(i + 1).toString(16), x]), p.ink, v => { p.ink = v; draw(); }, "ink"),
    h("div", {class: "row"}, h("button", {type: "button", class: "btn", "aria-pressed": String(p.ink === "."), "data-key": "rub", onclick: () => { p.ink = "."; draw(); }}, W.rub), h("button", {type: "button", class: "btn", onclick: use}, W.use)))));
}
function swatches(label, all, value, change, key) {
  const move = (e, i) => {
    const by = {ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1}[e.key];
    if (!by) return;
    e.preventDefault();
    const to = (i + by + all.length) % all.length;
    e.target.parentElement.children[to].focus();
  };
  const some = all.some(([v]) => v === value);
  return h("div", {class: "swatches", role: "radiogroup", "aria-label": label}, all.map(([v, c], i) => h("button", {type: "button", class: "swatch", role: "radio", "aria-checked": String(v === value),
    tabindex: v === value || !some && !i ? "0" : "-1", "aria-label": c.name, title: c.name, style: "background:" + c.hex, "data-key": key + v, onkeydown: e => move(e, i), onclick: () => change(v)})));
}

/* ---- lists: letters, things, questions, pairs, scenes ---- */

function field(f, d) {
  if (f.unless && d.moves === f.unless || f.with && !at(game, f.with)) return null;
  const change = v => { v === "" && f.may ? delete d[f.key] : d[f.key] = v; };
  if (f.kind === "picture") return pictureField(f, d);
  if (f.kind === "place") return h("label", {class: "field"}, h("span", {}, f.label), h("select", {onchange: e => { d[f.key] = e.target.selectedIndex; }}, at(game, f.from).map((x, i) => h("option", {selected: i === d[f.key]}, x[f.name]))));
  if (f.kind === "list") return h("fieldset", {class: "field"}, h("legend", {}, f.label), Array.from({length: f.most}, (_, i) => h("input", {type: "text", maxlength: f.max, "aria-label": `${f.label} ${i + 1}`, value: d[f.key][i] || "",
    onchange: e => { const all = [...e.target.parentElement.querySelectorAll("input")].map(x => x.value.trim()).filter(Boolean); d[f.key] = all; }})));
  if (f.kind === "choices") return h("fieldset", {class: "field wide"}, h("legend", {}, f.label), Array.from({length: f.most}, (_, i) => {
    const c = d[f.key][i] || {say: "", to: 1}, keep = () => { d[f.key][i] = c; d[f.key] = d[f.key].filter(x => x?.say.trim()); };
    return h("div", {class: "pair"}, h("input", {type: "text", maxlength: f.max, "aria-label": `${f.label} ${i + 1}`, value: c.say, onchange: e => { c.say = e.target.value; keep(); }}),
      h("select", {"aria-label": W.later, onchange: e => { c.to = game.story.scenes[e.target.selectedIndex].n; keep(); }}, game.story.scenes.map(s => h("option", {selected: s.n === c.to}, "→ " + s.n))));
  }));
  if (f.min !== undefined) return h("div", {class: "field set"}, h("span", {}, f.label), control(f, d[f.key] ?? f.min, change));
  const again = f.of && f.key === "moves" ? v => { change(v); draw(); } : change;
  return h("label", {class: "field" + (f.long ? " wide" : "")}, h("span", {}, f.label), control(f, d[f.key], again));
}
function list(l) {
  const items = at(game, l.path) || [], opened = open?.key.startsWith(l.path + "/") ? open : null;
  const words = x => l.chip.map(k => x[k]).filter(v => v !== undefined && v !== "").join(l.path === "/cards/pairs" ? " + " : " ");
  const about = x => {
    if (!l.says) return "";
    const of = key => l.fields.find(f => f.key === key).of.find(([v]) => v === x[key])[1], some = v => v && v !== "nothing";
    if (x.moves === "player") return of("moves");
    return [of("moves"), some(x.touch) || !some(x.hit) ? "touching it " + of("touch") : "", some(x.hit) ? "hitting it " + of("hit") : "", some(x.away) ? "if it gets away " + of("away") : "", x.rare ? of("rare") : `${x.many} at a time`].filter(Boolean).join("; ");
  };
  const chips = items.map((x, i) => {
    const key = `${l.path}/${i}`;
    return h("li", {class: l.says ? "chip-row" : null, style: l.says ? "width:100%" : null}, h("button", {type: "button", class: "chip" + (fresh.has(key) ? " fresh" : "") + (l.says ? " wide" : ""), "data-key": key, "aria-expanded": String(open?.key === key), onclick: () => toggle(key, x)},
      dot(game, key), l.letter ? h("span", {class: "letter"}, x[l.letter]) : null, x.picture ? picture(game, x.picture, 24) : null, l.letter ? words(x) || null : h(l.says ? "b" : "span", {}, words(x)), l.says ? h("span", {class: "muted small"}, about(x)) : null));
  });
  chips.push(h("li", {}, h("button", {type: "button", class: "chip add", "data-key": l.path + "/new", "aria-expanded": String(open?.key === l.path + "/new"), onclick: () => {
    const next = {...l.new};
    if (l.number) next[l.number] = Math.max(0, ...items.map(x => x[l.number])) + 1;
    toggle(l.path + "/new", next);
  }}, "+ " + W.add)));
  return h("div", {class: "box"}, h("h3", {}, `${l.title} (${items.length})`), h("ul", {class: "chips"}, chips), opened ? itemPanel(l, items, opened) : null);
}
function itemPanel(l, items, o) {
  const d = o.draft, i = o.key.endsWith("/new") ? -1 : +o.key.slice(l.path.length + 1), was = items[i];
  const save = () => {
    const edits = drawings(l, o);
    for (const f of l.fields) if (typeof d[f.key] === "string") d[f.key] = d[f.key].trim();
    if (i < 0) edits.push({add: l.path, item: d});
    else edits.push(...changes(o.key, was, d));
    edits.length ? edit(edits, i < 0 ? `${l.path}/${items.length}` : o.key) : shut();
  };
  const go = by => edit([{move: o.key, to: i + by}], `${l.path}/${i + by}`);
  const pic = l.fields.find(f => f.key === o.pic);
  return panel(l.title, [h("div", {class: "fields"}, l.fields.map(f => field(f, d)), pic ? library(pic, d) : null), h("div", {class: "row"}, saving(), closing(),
    i < 0 ? null : [h("button", {type: "button", class: "btn bad", onclick: () => edit([{remove: o.key}], `${l.path}/${Math.max(0, i - 1)}`)}, W.out),
      i > 0 ? h("button", {type: "button", class: "btn", onclick: () => go(-1)}, W.earlier) : null, i < items.length - 1 ? h("button", {type: "button", class: "btn", onclick: () => go(1)}, W.later) : null])], save);
}
/* What a game has one of, or none: what is thrown, and the power. */
function single(l) {
  const x = at(game, l.path), o = open?.key === l.path ? open : null;
  if (!x) return null;
  const words = l.fields.filter(f => f.kind !== "picture").map(f => f.of ? f.of.find(([v]) => v === x[f.key])[1] : f.unit ? x[f.key] + f.unit : f.key === "many" ? `${x.many} at once` : x[f.key]);
  const pic = o && l.fields.find(f => f.key === o.pic);
  return h("div", {class: "box"}, h("h3", {}, l.title), h("ul", {class: "chips"}, h("li", {}, h("button", {type: "button", class: "chip", "data-key": l.path, "aria-expanded": String(!!o), onclick: () => toggle(l.path, x)}, x.picture ? picture(game, x.picture, 24) : null, words.join("; ")))),
    o ? panel(l.title, [h("div", {class: "fields"}, l.fields.map(f => field(f, o.draft)), pic ? library(pic, o.draft) : null), h("div", {class: "row"}, saving(), closing())], () => {
      const edits = [...drawings(l, o), ...changes(l.path, x, o.draft)];
      edits.length ? edit(edits, l.path) : shut();
    }) : null);
}
const drawings = (l, o) => Object.entries(o.pictures || {}).filter(([n]) => l.fields.some(f => f.kind === "picture" && o.draft[f.key] === n)).map(([n, v]) => ({set: "/pictures/" + n, to: v}));
const changes = (path, was, d) => [...new Set([...Object.keys(was), ...Object.keys(d)])].filter(k => JSON.stringify(was[k]) !== JSON.stringify(d[k])).map(k => d[k] === undefined ? {remove: `${path}/${k}`} : {set: `${path}/${k}`, to: d[k]});
function squares(s) {
  const rows = at(game, s.path), legend = at(game, s.legend), all = [".", "#", ...Object.keys(legend)];
  const name = v => v === "." ? s.empty : v === "#" ? s.wall : legend[v]?.name || v;
  return h("div", {class: "box"}, h("h3", {}, s.title), h("p", {class: "small muted"}, s.help), h("div", {class: "squares", style: `grid-template-columns:repeat(${rows[0].length},minmax(0,44px))`}, rows.flatMap((row, y) => [...row].map((v, x) =>
    h("button", {type: "button", class: v === "#" ? "wall" : null, "data-key": `sq${x},${y}`, "aria-label": `${y + 1}, ${x + 1}: ${name(v)}`, onclick: () => edit([{set: `${s.path}/${y}`, to: row.slice(0, x) + all[(all.indexOf(v) + 1) % all.length] + row.slice(x + 1)}], `sq${x},${y}`)}, legend[v] ? picture(game, legend[v].picture, 36) : "")))));
}
function pattern(s) {
  const now = at(game, s.path);
  return h("div", {class: "box"}, h("h3", {}, s.title), h("p", {class: "small muted"}, s.help), h("div", {class: "row"}, h("div", {class: "squares", style: "grid-template-columns:repeat(8,minmax(0,44px))"}, [...now].map((v, i) =>
    h("button", {type: "button", class: v === "x" ? "beat" : null, "aria-pressed": String(v === "x"), "aria-label": String(i + 1), "data-key": "beat" + i, onclick: () => edit([{set: s.path, to: now.slice(0, i) + (v === "x" ? "." : "x") + now.slice(i + 1)}], "beat" + i)})))));
}

/* ---- the sections, in the order page.json has them ---- */

let stills = [];
const sections = {
  screens() {
    stills.forEach(s => s.close()); stills = [];
    const frames = game.pages.map((p, k) => {
      const c = h("canvas", {"aria-hidden": "true"}), key = "/pages/" + k;
      stills.push(preview(c, game, {page: k, still: true}));
      return h("button", {type: "button", class: "frame", "data-key": key, "aria-expanded": String(open?.key === key), onclick: () => { toggle(key, {words: p.words.map(forTyping), buttons: p.buttons.map(b => b.label), picture: p.picture}); if (open) openPage(k); }},
        c, dot(game, key), " ", pageName(game, p.kind));
    });
    return h("div", {class: "box"}, h("h3", {}, PAGE.titles.screens), h("div", {class: "strip"}, frames), open?.key.startsWith("/pages/") ? pagePanel() : null);
  },
  parts: () => partsOf(game).filter(p => PAGE.parts[p]).flatMap(p => {
    const s = PAGE.parts[p];
    return [...s.lists.map(list), ...(s.singles || []).map(single), s.squares ? squares(s.squares) : null, s.pattern ? pattern(s.pattern) : null,
      s.settings.length || s.note ? h("div", {class: "box"}, h("div", {class: "rows"}, s.settings.map(setting)), s.note ? h("p", {class: "small muted"}, s.note) : null) : null];
  }),
  numbers() {
    const parts = partsOf(game), all = PAGE.numbers.filter(n => n.only.some(p => parts.includes(p)));
    return all.length ? h("div", {class: "box"}, h("h3", {}, PAGE.titles.numbers), h("div", {class: "rows"}, all.map(setting))) : null;
  },
  names: () => h("div", {class: "box"}, h("h3", {}, PAGE.titles.names), h("ul", {class: "chips"}, PAGE.names.map(f => h("li", {}, h("button", {type: "button", class: "chip", "data-key": f.path, "aria-expanded": String(open?.key === f.path), onclick: () => toggle(f.path, {v: at(game, f.path)})}, dot(game, f.path), h("span", {class: "muted small"}, f.label), h("b", {}, at(game, f.path)))))),
    PAGE.names.filter(f => f.path === open?.key).map(f => panel(f.label, [h("label", {class: "field"}, h("span", {}, f.label), control(f, open.draft.v, v => { open.draft.v = v; })), h("div", {class: "row"}, saving(), closing())],
      () => open.draft.v.trim() === at(game, f.path) ? shut() : edit([{set: f.path, to: open.draft.v.trim()}], f.path)))),
  look: () => h("div", {class: "box"}, h("h3", {}, PAGE.titles.look), h("div", {class: "rows"}, PAGE.look.filter(f => at(game, f.path) !== undefined).map(f => h("div", {class: "set"}, h("span", {}, f.label), h("span", {class: "small"}, at(game, f.path)), h("div", {class: "wide"}, swatches(f.label, PAGE.colours.map(c => [c.name, c]), at(game, f.path), v => edit([{set: f.path, to: v}], f.path + v), f.path)))))),
  sounds: () => h("div", {class: "box"}, h("h3", {}, PAGE.titles.sounds), h("div", {class: "rows"}, PAGE.sounds.rows.map(f => setting({...f, of: PAGE.sounds.of})))),
  versions: () => h("div", {class: "box"}, h("h3", {}, W.versions), h("ul", {class: "chips"}, versions.map(v => h("li", {}, h("button", {type: "button", class: "chip", "data-key": "v" + v.n, "aria-current": v.n === now ? "true" : null, onclick: () => post("/api/talk/press", {what: "version " + v.n})}, `${v.n} ${v.label}`))))),
  plays: () => budget ? h("div", {class: "box"}, h("h3", {}, PAGE.titles.plays), gauge()) : null
};
/* Where it plays, in words; and how full the smallest board is, once that is measured. */
export const gauge = () => budget ? h("div", {}, h("p", {}, budget.plays), typeof budget.room !== "number" ? null : [h("p", {class: "small", style: "margin-top:8px"}, PAGE.adult.plays.room), h("div", {class: "gauge", role: "meter", "aria-label": PAGE.adult.plays.room, "aria-valuemin": 0, "aria-valuemax": 100, "aria-valuenow": Math.min(100, budget.room)}, h("div", {style: `width:${Math.min(100, budget.room)}%`})), h("p", {class: "small muted"}, budget.words)]) : null;

function pagePanel() {
  const k = +open.key.slice(7), p = game.pages[k], d = open.draft, f = {key: "picture", label: PAGE.parts.trace.lists[0].fields[2].label, may: true};
  const save = () => {
    const words = d.words.map(w => fromTyping(w.trim())).filter(Boolean), edits = [];
    if (JSON.stringify(words) !== JSON.stringify(p.words)) edits.push({set: open.key + "/words", to: words});
    d.buttons.forEach((b, i) => { if (b.trim() !== p.buttons[i].label) edits.push({set: `${open.key}/buttons/${i}/label`, to: b.trim()}); });
    if (d.picture !== p.picture) edits.push(...Object.entries(open.pictures || {}).map(([n, v]) => ({set: "/pictures/" + n, to: v})), d.picture ? {set: open.key + "/picture", to: d.picture} : {remove: open.key + "/picture"});
    edits.length ? edit(edits, open.key) : shut();
  };
  const slots = d.words.some(w => /\[/.test(w));
  return panel(pageName(game, p.kind), [h("div", {class: "fields"},
    d.words.map((w, i) => h("label", {class: "field"}, h("span", {}, `${PAGE.titles.names.split(" ").pop().replace(/^./, c => c.toUpperCase())} ${i + 1}`), h("input", {type: "text", maxlength: 60, value: w, oninput: e => { d.words[i] = e.target.value; }}))),
    d.buttons.map((b, i) => h("label", {class: "field"}, h("span", {}, PAGE.page_button), h("input", {type: "text", maxlength: 16, value: b, oninput: e => { d.buttons[i] = e.target.value; }}))),
    p.kind === "play" ? null : pictureField(f, d), open.pic ? library(f, d) : null),
    slots ? h("p", {class: "small muted"}, W.slots) : null, h("div", {class: "row"}, saving(), closing())], save);
}

/* ---- drawing it ---- */

export function draw() {
  const el = $("board"), whole = ["storyboard", "making", "playing"].includes(state);
  el.hidden = !game || ["card", "care", "welcome"].includes(state);
  if (el.hidden) return;
  redraw(el, h("header", {}, h("h2", {}, whole ? W.whole : W.so_far), h("span", {class: "muted"}, W.press)), (whole ? PAGE.whole : PAGE.early).flatMap(s => sections[s]()));
}
export function update(s) {
  const was = game;
  ({game, versions, version: now, state, budget} = s);
  if (open && was !== game) open = null;
  draw();
  saved();
  reach();
}
function saved() {
  const v = told && told === now && versions.find(x => x.n === now);
  if (v) {
    tell(fill(more ? W.saved_with : W.saved, {n: v.n, label: v.label}), undoButton());
    told = 0;
    if (focusNext) $("board").querySelector(`[data-key="${CSS.escape(focusNext)}"]`)?.focus();
    focusNext = null;
  }
}
export function mark(path) { fresh.add(path); clearTimeout(mark.t); mark.t = setTimeout(() => { fresh.clear(); draw(); }, 6000); }
