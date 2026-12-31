// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What every part of the page uses: its words, elements, the server, and
 * reading and naming places in a description. */

export const $ = id => document.getElementById(id);
export const PAGE = await fetch("/page.json").then(r => r.json());
export const W = PAGE.words;
export const fill = (text, slots) => text.replace(/\{(\w+)\}/g, (m, k) => slots[k] ?? m);

/* h("button", {class: "btn", onclick: f}, "words", child) */
export function h(tag, props, ...kids) {
  const el = document.createElement(tag);
  for (const [k, v] of Object.entries(props || {})) {
    if (v === undefined || v === null || v === false) continue;
    if (k.startsWith("on")) el.addEventListener(k.slice(2), v);
    else if (k === "value" || k === "checked") el[k] = v;
    else el.setAttribute(k, v === true ? "" : v);
  }
  el.append(...kids.flat(Infinity).filter(k => k !== null && k !== undefined && k !== false));
  return el;
}

/* "1 line", "5 lines": the words for one and for more than one. */
export const count = (text, n) => fill(n === 1 ? text[0] : text[1], {n});

/* Draws a part of the page again and leaves the keyboard where it was. */
export function redraw(el, ...kids) {
  const key = el.contains(document.activeElement) ? document.activeElement.dataset.key : null;
  el.replaceChildren(...kids.flat(Infinity).filter(Boolean));
  if (key) el.querySelector(`[data-key="${CSS.escape(key)}"]`)?.focus();
}

export async function post(path, body) {
  try {
    const r = await fetch(path, {method: "POST", headers: {"Content-Type": "application/json"}, body: JSON.stringify(body || {})});
    if (r.status === 204) return {};
    const said = await r.json();
    if (said.adult) dispatchEvent(new Event("no-adult"));     // the page asks again
    return said.error ? {refused: true, why: W.failed} : said;
  } catch { return {refused: true, why: W.lost_touch}; }
}

export const untell = () => $("told").replaceChildren();
/* A line at the foot of the page, for a while. */
let gone;
export function tell(text, button) {
  clearTimeout(gone);
  $("told").replaceChildren(text, ...(button ? [button] : []));
  gone = setTimeout(() => $("told").replaceChildren(), 7000);
}

const steps = path => path.slice(1).split("/").map(s => s.replaceAll("~1", "/").replaceAll("~0", "~"));
export const at = (game, path) => steps(path).reduce((node, s) => node?.[s], game);
export function put(game, path, value) {
  const all = steps(path), last = all.pop(), home = all.reduce((node, s) => node[s], game);
  if (home) home[last] = value;
}

/* Who wrote what is at `path`: the longest name in written_by that covers it. */
export function wrote(game, path) {
  const by = game.written_by || {};
  const key = Object.keys(by).filter(k => path === k || path.startsWith(k + "/")).sort((a, b) => b.length - a.length)[0];
  return key ? {key, by: by[key]} : null;
}
/* The line a path is in: what is shown, read and ticked as one. A question and
 * its answers are one line, and so is a pair, a scene or a button. */
const LISTS = Object.values(PAGE.parts).flatMap(p => p.lists).filter(l => !l.says).map(l => l.path + "/");
export function lineOf(path) {
  const list = LISTS.find(l => path.startsWith(l));
  return list ? list + path.slice(list.length).split("/")[0] : path.replace(/^(\/pages\/\d+\/buttons\/\d+)\/.*/, "$1");
}
/* What the server says is still to be read, written into the game line by line. */
export function settle(game, paths) {
  const by = game.written_by ||= {};
  for (const k of unread(game)) by[k] = "model, read by an adult";
  for (const p of paths) by[lineOf(p)] = "model";
}
export const unread = game => Object.entries(game?.written_by || {}).filter(([, by]) => by === "model").map(([k]) => k);
export const dot = (game, path) => wrote(game, path)?.by === "model" ? h("span", {class: "dot", role: "img", "aria-label": W.model, title: W.model}) : null;

/* A line of a screen as a person reads it: {score} is [count] while it is
 * typed, and an example number where it is only shown. */
export const forTyping = line => fill(line, Object.fromEntries(Object.entries(PAGE.slots).map(([k, v]) => [k, `[${v}]`])));
export const fromTyping = line => Object.entries(PAGE.slots).reduce((s, [k, v]) => s.replaceAll(`[${v}]`, `{${k}}`), line);
export function forReading(line, game) {
  const n = game.numbers, t = game.trace;
  return fill(line, {title: game.title, score: "…", stage: "…", best: "…", time: "…", goal: n.goal || "…", lives: n.lives, n: "…", of: t ? Math.min(t.round, t.items.length) : "…", it: PAGE.slots.it});
}
export const partsOf = game => [game.parts.main, ...game.parts.also];
export const pageName = (game, kind) => (game.trace && PAGE.pages_trace[kind]) || PAGE.pages[kind];
