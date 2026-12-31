// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The talk: what was heard, what the maker says, the picture buttons, and the
 * one stream of events everything on the page comes from. */

import {$, h, PAGE, W, fill, post, put, redraw, tell, unread, untell} from "/common.js";
import * as stage from "/stage.js";
import * as board from "/board.js";
import * as adult from "/adult.js";
import * as card from "/card.js";
import * as voice from "/voice.js";
import * as gate from "/gate.js";

/* Everything the page knows. All of it came from the server, so a reload loses
 * nothing but the sound. */
const S = {state: "welcome", n: 0, heard: null, says: [], question: null, guess: null, game: null, id: "", version: 0,
           versions: [], budget: null, busy: null, care: null, needs: null, fetching: "", engine: false, hearing: false, replay: null, away: 0, worry: "", quiet: false};
let pressed = null, demos = [], steps = [];

document.querySelectorAll("[data-word]").forEach(el => { el.textContent = W[el.dataset.word]; });
$("typed").placeholder = W.type;

/* ---- the turn: what was heard, and what the maker says to it ---- */

function heard() {
  const t = S.heard?.text;
  if (!t) return null;
  const marks = (S.heard.marks || []).map(m => m.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"));
  const bits = t.split(new RegExp(`(█+${marks.length ? "|\\b(?:" + marks.join("|") + ")\\b" : ""})`, "gi"));
  return h("div", {class: "p"}, h("b", {}, W.heard), bits.map((b, i) => !b ? null : b[0] === "█" ? h("span", {class: "cut", role: "img", "aria-label": W.cut}, b) : i % 2 ? h("mark", {}, b) : b),
    h("button", {type: "button", onclick: () => { $("typed").value = t.includes("█") ? "" : t; $("typed").focus(); }}, W.fix));
}
function guess() {
  if (!S.guess?.sure || !["understanding", "asking"].includes(S.state) || S.versions.length > 1) return null;
  return h("p", {class: "sure yes"}, `✓ ${W.understood}: ${PAGE.part_names[S.guess.main]}`);
}
const making = () => S.state === "making" && steps.length ? h("ul", {class: "steps"}, steps.map((s, i) => h("li", {class: i < steps.length - 1 ? "done" : "now"}, s))) : null;
let shown = [];
function turn() {
  // Lines that stand stay, so that a screen reader reads only the new one.
  const el = $("turn"), key = JSON.stringify([S.heard, S.says[0]?.n]);
  if (el.dataset.turn !== key) { el.replaceChildren(...[heard()].filter(Boolean)); el.dataset.turn = key; shown = []; }
  for (const s of S.says) if (!shown.includes(s.n)) { shown.push(s.n); el.append(h("p", {class: "m"}, h("b", {}, W.says), s.text)); }
  el.querySelectorAll(".sure,.steps,.asked").forEach(x => x.remove());
  // After the care page the question is there again and nothing is spoken: it is read.
  if (!S.says.length && !S.quiet && S.question?.text && S.state !== "welcome") el.append(h("p", {class: "m asked"}, h("b", {}, W.says), S.question.text));
  const first = el.querySelector(".m"), more = guess(), list = making();
  if (more) first ? first.after(more) : el.append(more);
  if (list) el.prepend(list);
}

/* ---- the picture buttons ---- */

function show(p) {
  const s = p.show || {};
  if (s.play) {
    const c = h("canvas", {"aria-hidden": "true"});
    fetch(`/api/game/${S.id}/pick-${p.id}/description.json`).then(r => r.ok ? r.json() : null).then(g => {
      if (g && c.isConnected) demos.push(stage.preview(c, g, matchMedia("(prefers-reduced-motion:reduce)").matches ? {page: g.pages.findIndex(x => x.kind === "play"), still: true} : {demo: true}, `/api/game/${S.id}/pick-${p.id}`));
    });
    return c;
  }
  if (!s.pic && !s.words) return null;
  const hand = s.words && (S.game?.trace || S.state === "welcome" && /^[a-z ]+$/.test(s.words)) && !s.pic;
  return h("span", {class: "show" + (s.pic && s.words ? " both" : ""), "aria-hidden": "true"}, s.pic ? stage.picture(S.game, s.pic, 64) : null, s.words ? h("span", {class: hand ? "hand" : null}, s.words) : null);
}
function picks() {
  const el = $("picks"), q = S.quiet ? null : S.question, key = JSON.stringify([q, S.state === "asking", S.state === "not understood" && S.n, S.away, S.quiet]);
  if (el.dataset.of === key) return;
  el.dataset.of = key;
  const inside = el.contains(document.activeElement);
  demos.forEach(d => d.close()); demos = [];
  const all = q?.picks || [];
  el.className = (S.state === "not understood" && S.n > 1 || S.away > 2) && all.some(p => p.show) ? "large" : ["", "", "two", "", "four"][all.length] || "";
  el.setAttribute("aria-label", q?.text || W.not_sure);
  el.replaceChildren(...(S.quiet ? [] : S.state === "welcome" ? [h("p", {}, W.not_sure)] : S.state === "asking" ? [h("p", {class: "muted"}, W.ask_player)] : []), ...all.map(p => {
    const look = show(p);
    return h("button", {type: "button", class: "pick" + (look ? "" : " word"), "aria-pressed": "false", onclick: e => {
      if (pressed === q.id) return;
      pressed = q.id; voice.hush();
      e.currentTarget.setAttribute("aria-pressed", "true");
      post("/api/talk/pick", {question: q.id, pick: p.id});
    }}, look, p.text);
  }));
  pressed = null;
  if (inside) $("talk").focus({preventScroll: true});
}

/* ---- what else can be pressed, by state ---- */

const press = what => () => { voice.hush(); post("/api/talk/press", {what}); };
const button = (words, go, main) => h("button", {type: "button", class: "btn" + (main ? " main" : ""), "data-key": words, onclick: go}, words);
const make = () => { voice.hush(); post("/api/talk/make"); };
const ACTIONS = {
  storyboard: () => [button(W.make, make, true)],
  playing: () => [button(W.card, press("card"), true), button(W.change, press("back"))],
  card: () => [button(W.back, press("back"))],
  asking: () => S.game ? [button(W.show_me, press("show me"))] : [],      // there is none yet while its questions are said
  "not understood": () => S.n > 1 || !S.game ? [] : [button(W.show_me, press("show me"))]
};

/* ---- a replayed talk says so, and says what to press ---- */

function replay() {
  const r = S.replay, el = $("replay");
  el.hidden = !r || S.state === "care";
  if (el.hidden) return;
  const say = text => h("button", {type: "button", "data-key": text, onclick: () => { voice.hush(); post("/api/talk/text", {text}); }}, "“" + text + "”");
  redraw(el, h("p", {}, h("b", {}, r.of ? fill(PAGE.replay.step, r) : PAGE.replay.one), " ", r.text, " ", r.do), r.says.map(s => say(s.text ?? s)),
    r.moments.length ? h("details", {}, h("summary", {}, PAGE.replay.moments), h("div", {}, r.moments.map(m => h("button", {type: "button", onclick: e => { e.currentTarget.closest("details").open = false; post("/api/talk/text", {text: m.text}); }}, h("b", {}, m.about), h("br"), "“" + m.text + "”")))) : null);
}

/* ---- somebody is hurt or afraid: the words, and who to call ---- */

let country = "";
function helped() {
  const c = S.care, lines = c?.lines || [S.says.at(-1)?.text || ""], all = c?.services || [], here = all.find(x => x.code === country);
  const number = (name, n, more) => h("li", {}, h("b", {}, n), " ", name, more ? h("span", {class: "small muted"}, " " + more) : null);
  return [c?.strip ? h("p", {class: "small muted"}, c.strip) : null, lines.map(t => h("p", {class: "words"}, t)),
    all.length ? h("label", {class: "field"}, h("span", {}, W.country), h("select", {"data-key": "country", onchange: e => { country = e.target.value; draw(); }}, h("option", {value: ""}, W.country_none), all.map(x => h("option", {value: x.code, selected: x.code === country}, x.name)))) : null,
    all.length ? h("ul", {class: "numbers"}, here ? [here.emergency?.number ? number(W.emergency, here.emergency.number, here.emergency.note) : h("li", {}, W.emergency_none), here.lines.map(l => number(l.name, l.number, [l.for, l.hours].filter(Boolean).join(", ")))] : h("li", {}, c.elsewhere)) : null,
    button(c?.button || W.go_on, press("go on"))];
}

/* ---- the whole page, from what it knows ---- */

function draw() {
  const care = S.state === "care";
  $("main").dataset.state = S.state;
  $("talk").hidden = $("strip").hidden = care; $("care").hidden = !care;
  if (care) redraw($("care"), helped());
  stage.pause(care);
  stage.wantConsole(["storyboard", "playing", "card"].includes(S.state));
  if (care) untell();
  turn(); picks();
  // Not understood, and perhaps about somebody: no picture until they go on.
  redraw($("actions"), S.quiet ? [button(W.go_on, () => { S.quiet = false; soon(); })] : (ACTIONS[S.state] || (() => []))());
  $("new").hidden = !S.game || care;
  $("kept").hidden = !["welcome", "asking", "understanding"].includes(S.state);
  const rests = S.state === "not understood" && S.n > 1;
  voice.allow(S.replay && !S.hearing ? () => { const t = S.replay.says[0]; if (t) post("/api/talk/text", {text: t.text ?? t}); } : S.hearing, rests);
  board.update(S); adult.update(S); card.update(S);
  const at = S.versions.findIndex(v => v.n === S.version);
  stage.history(at > 0, at >= 0 && at < S.versions.length - 1);
  replay();
}
let due = 0;
const soon = () => { if (!due) due = requestAnimationFrame(() => { due = 0; draw(); }); };

/* ---- the events ---- */

let last = 0;                       // the newest line said, so that none is said twice
const on = {
  now(d) {
    Object.assign(S, {state: d.state, n: d.n, heard: d.heard, says: d.says, question: d.question, guess: d.guess, game: d.description, id: d.id, version: d.version,
                      versions: d.versions, budget: d.budget, hearing: d.hearing, replay: d.replay, away: 0, engine: !!d.engine, needs: d.needs || null, care: d.care || null, worry: d.worry || "", quiet: !!d.worry});
    steps = [];
    voice.hush();
    if (!d.says.some(s => s.n >= last)) last = 0;      // the game maker was started again
    d.says.forEach(s => { if (s.n > last) voice.say(last = s.n); });
    stage.show(S.game, true, S);
    draw();
    if (S.state === "welcome" && document.activeElement === document.body) $("typed").focus({preventScroll: true});
  },
  worry(d) { S.worry = d.text; S.quiet = true; },
  heard(d) { S.worry = ""; S.quiet = false; S.heard = d.text ? d : null; S.says = []; voice.hush(); },
  say(d) { if (d.n <= last) return; last = d.n; S.says = [...S.says, d]; voice.say(d.n); },
  state(d) { S.state = d.name; S.n = d.n || 0; steps = []; if (["making", "card"].includes(d.name)) scrollTo(0, 0); if (d.name === "playing") stage.start(); if (d.name === "care") setTimeout(() => $("care").focus(), 50); },
  guess(d) { S.guess = d; },
  question(d) { S.question = d.picks.length ? d : null; S.away = 0; },
  ready() {},
  busy(d) { steps.push(d.what); },
  budget(d) { S.budget = d.plays ? d : null; },
  hearing(d) { S.hearing = d.on; },
  deaf() { tell(W.mic_no); },
  needs(d) { S.needs = d.needs; S.fetching = ""; },
  fetching(d) { S.fetching = d.failed ? W.fetch_no : d.what; },
  not_kept() { tell(W.not_kept); },
  field(d) { change(d); },
  item(d) { change(d); board.mark(d.path); },
  away(d) { S.away = d.n; },
  cannot() {}, care(d) { S.care = d; country = ""; }, left_out() {},
  replay(d) { S.replay = d; },
  unread(d) {                          // in place: a form that is open stays open
    if (!S.game) return;
    unread(S.game).filter(k => !d.paths.includes(k)).forEach(k => { S.game.written_by[k] = "model, read by an adult"; });
    d.paths.forEach(k => { S.game.written_by[k] = "model"; });       // what the AI wrote meanwhile is to be read too
  },
  async version(d) {
    if (!S.versions.some(v => v.n === d.n)) S.versions = [...S.versions, {n: d.n, label: d.label}];
    const first = !S.game;
    S.version = d.n; S.id = d.id;
    const game = await fetch(`/api/game/${d.id}/${d.n}/description.json`).then(r => r.ok ? r.json() : null);
    if (!game || S.version !== d.n) return;
    S.game = game; stage.show(game, first, S); soon();
  }
};
function change(d) {
  if (!S.game) return;
  S.game = structuredClone(S.game);
  put(S.game, d.path, d.value);
  stage.changed(S.game);
}
let stream = null, lost;
const found = () => { clearTimeout(lost); lost = 0; $("lost").hidden = true; };
const gone = () => { lost ||= setTimeout(() => { $("lost").hidden = false; }, 1500); };
function listen() {
  $("main").hidden = $("voice").hidden = false;
  stream = new EventSource("/api/talk/events");
  for (const [name, act] of Object.entries(on)) stream.addEventListener(name, e => { act(JSON.parse(e.data)); soon(); });
  stream.addEventListener("rest", () => begin());
  stream.onopen = found;
  stream.onerror = () => { gone(); if (stream.readyState === EventSource.CLOSED) setTimeout(begin, 1000); };
}

/* Nothing of the talk is asked for before an adult has said to be here; the
 * server would refuse it. The same when nobody has touched it for long. */
async function begin() {
  stream?.close(); stream = null;
  let is;
  try { is = await (await fetch("/api/adult")).json(); found(); } catch { gone(); setTimeout(begin, 1500); return; }
  if (is.here) { gate.shut(); if (!stream) listen(); return; }
  voice.stop(); stage.pause(true); untell(); $("adult").close();
  $("main").hidden = $("replay").hidden = $("new").hidden = $("voice").hidden = true;
  gate.open(is.game, begin);
}
addEventListener("no-adult", () => { if ($("gate").hidden) begin(); });
let touched = 0;
for (const kind of ["pointerdown", "keydown"]) addEventListener(kind, () => {
  if (!stream || performance.now() - touched < 60000) return;
  touched = performance.now(); post("/api/adult/touch");
}, true);

/* ---- typing, and the buttons at the top ---- */

$("answer").addEventListener("submit", e => {
  e.preventDefault();
  const text = $("typed").value.trim();
  if (!text) return;
  $("typed").value = ""; voice.hush();
  post("/api/talk/text", {text});
});
$("new").onclick = () => { voice.hush(); post("/api/talk/start"); $("typed").focus(); };
const voiceWords = () => { $("voice").textContent = voice.speaking() ? W.voice_on : W.voice_off; };
$("voice").onclick = () => { voice.setSpeaking(!voice.speaking()); voiceWords(); };
voiceWords();
voice.setup();
stage.setup({onUndo: () => post("/api/talk/undo"), onRedo: () => post("/api/talk/redo")});
begin();
