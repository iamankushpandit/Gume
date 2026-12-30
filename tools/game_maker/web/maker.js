// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The game maker's page. It talks to maker.py on this computer and to nothing
 * else; the server's own header forbids it (Content-Security-Policy).
 *
 * One screen at a time, named after the # in the address, so Back works. A
 * screen is drawn again when something it shows has changed; what was typed is
 * kept across that by the field's id, and the running game is one element that
 * is moved and never made again while it is the same game on the same console. */
"use strict";
const $ = id => document.getElementById(id);
const esc = s => String(s === undefined || s === null ? "" : s).replace(/[&<>"']/g, c => "&#" + c.charCodeAt(0) + ";");
const plural = (n, word) => n + " " + word + (n === 1 ? "" : "s");

let asked = 0;                      // how often it has been asked for all it knows
let S = null;                       // what the maker knows: /api/state
let job = null, result = null;      // what it is doing, and what came of the last thing
let lines = [], next = 0;           // everything it has said
let shape = "";                     // the console the game runs in
let showing = 0;                    // the version on the stage; 0 is the one the game is
let typed = {};                     // field id -> what is in it
let draft = null;                   // a new game being asked about
let cards = null, cardAt = "", done = null, dismissed = null, gone = false;

/* ---- asking the maker ---- */

async function api(path, body) {
  const r = await fetch(path, body === undefined ? {} : body instanceof ArrayBuffer
    ? {method: "POST", headers: {"Content-Type": "application/octet-stream"}, body}
    : {method: "POST", headers: {"Content-Type": "application/json"}, body: JSON.stringify(body)});
  return r.json();
}
async function ask(path, body) {
  const r = await api(path, body);
  if (r.error) { tell("That did not work", r.error); return null; }
  await refresh();
  return r;
}
async function refresh() {
  asked++;
  S = await api("/api/state");
  asked++;
  job = S.job; result = S.result;
  if (!S.consoles.some(c => c.key === shape)) shape = S.consoles[0].key;
  draw();
}

/* ---- small pieces ---- */

const I = {
  back: '<path d="M15 5l-7 7 7 7"/>', check: '<path d="M4 12.5l5 5L20 6.5"/>', cross: '<path d="M6 6l12 12M18 6 6 18"/>',
  sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M5 5l2 2M17 17l2 2M19 5l-2 2M7 17l-2 2"/>',
  sd: '<path d="M6 3h8l4 4v14H6zM9.5 7v3M12.5 7v3"/>',
  grid: '<rect x="3" y="5" width="8" height="6"/><rect x="13" y="5" width="8" height="6"/><rect x="3" y="14" width="8" height="6"/><rect x="13" y="14" width="8" height="6"/>',
  share: '<path d="M12 15V4M8 8l4-4 4 4M5 13v7h14v-7"/>', undo: '<path d="M9 6 4 11l5 5M4 11h10a4.5 4.5 0 0 1 0 9h-3"/>',
  arrow: '<path d="M4 12h15M13 6l6 6-6 6"/>', stop: '<rect x="6" y="6" width="12" height="12"/>',
  wrench: '<path d="M14 6a4.5 4.5 0 0 0 5.5 5.5L10 21l-4-4 9.5-9.5"/>', pause: '<path d="M8 5v14M16 5v14"/>',
  list: '<path d="M4 6l2 2 3-4M12 6h8M4 13l2 2 3-4M12 13h8M12 20h8"/>',
};
const ico = n => `<svg class="i" viewBox="0 0 24 24" aria-hidden="true">${I[n]}</svg>`;
/* A button: what it does is the name of a function in DO, and its word. */
const btn = (act, words, cls = "", arg = "", more = "") =>
  `<button type="button" class="btn ${cls}" data-do="${act}" data-arg="${esc(arg)}" ${more}>${words}</button>`;
const link = (to, words, cls = "") => `<a class="btn ${cls}" href="#/${to}">${words}</a>`;
const KICO = {
  touch: '<svg class="k" viewBox="0 0 40 32" aria-hidden="true"><rect x="2" y="2" width="36" height="28" rx="3" fill="none" stroke="currentColor" stroke-width="2.5"/><rect x="7" y="6.5" width="26" height="19" fill="currentColor"/></svg>',
  wide: '<svg class="k" viewBox="0 0 46 32" aria-hidden="true"><rect x="2" y="2" width="42" height="28" rx="3" fill="none" stroke="currentColor" stroke-width="2.5"/><rect x="6.5" y="6" width="33" height="20" fill="currentColor"/></svg>',
  hand: '<svg class="k" viewBox="0 0 24 36" aria-hidden="true"><rect x="1.5" y="1.5" width="21" height="33" rx="4" fill="none" stroke="currentColor" stroke-width="2.2"/><rect x="5" y="5" width="14" height="11" fill="currentColor"/><path d="M8 20.5v6M5 23.5h6" stroke="currentColor" stroke-width="2.2"/><circle cx="17" cy="23.5" r="2.2" fill="currentColor"/></svg>',
  tv: '<svg class="k" viewBox="0 0 46 34" aria-hidden="true"><rect x="2" y="2" width="42" height="24" rx="2" fill="none" stroke="currentColor" stroke-width="2.5"/><rect x="5.5" y="5.5" width="35" height="17" fill="currentColor"/><path d="M14 32h18" stroke="currentColor" stroke-width="2.5"/></svg>',
};
const kico = c => KICO[c.kind === "touch" && c.w > 400 ? "wide" : c.kind];
const bar = (n, label) => `<div class="bar-track" role="progressbar" aria-valuenow="${Math.round(n)}" aria-valuemin="0" aria-valuemax="100" aria-label="${label}"><div class="bar-fill" style="width:${n}%"></div></div>`;
const size = n => n >= 1e9 ? (n / 1e9).toFixed(1) + " GB" : Math.max(1, Math.round(n / 1e6)) + " MB";
function long(seconds) {
  if (seconds < 75) return seconds < 20 ? "a few seconds" : "a minute";
  const m = Math.round(seconds / 60);
  return m < 75 ? m + " minutes" : (Math.round(m / 30) / 2) + " hours";
}
function when(text) {
  const d = new Date(text.replace(" ", "T")), day = x => new Date(x).setHours(0, 0, 0, 0);
  const ago = Math.round((day(new Date()) - day(d)) / 864e5);
  return ago === 0 ? "today" : ago === 1 ? "yesterday" : d.toLocaleDateString("en-GB", {day: "numeric", month: "long"});
}
const step = (cls, t) => `<li class="${cls}"${cls === "now" ? ' aria-current="step"' : ""}><span class="dot">${cls === "done" ? ico("check") : ""}</span>${t}</li>`;

function dialog(html) {
  $("box").innerHTML = html;
  if (!$("box").open) $("box").showModal();
}
function tell(title, words) {
  dialog(`<h2>${esc(title)}</h2><p>${esc(words)}</p><div class="row">${btn("close", "OK", "main")}</div>`);
}

/* ---- the console on the stage, in its own pixels ---- */

const screw = (x, y) => `<circle cx="${x}" cy="${y}" r="5.5" fill="var(--body-lo)" stroke="var(--body-hi)" stroke-width="1.5"/>`;
function body(c) {
  const w = c.w, h = c.h + c.bar, m = w > 400 ? 26 : 24;
  if (c.kind === "touch") return {w: w + 2 * m, h: h + 2 * m, x: m, y: m, show: h + 2 * m,
    svg: `<rect x="1" y="1" width="${w + 2 * m - 2}" height="${h + 2 * m - 2}" rx="10" fill="var(--body)" stroke="var(--body-hi)" stroke-width="2"/>${screw(11, 11)}${screw(w + 2 * m - 11, 11)}${screw(11, h + 2 * m - 11)}${screw(w + 2 * m - 11, h + 2 * m - 11)}<rect x="${m - 6}" y="${m - 6}" width="${w + 12}" height="${h + 12}" rx="3" fill="#05060a"/><rect x="${w / 2 + m - 16}" y="${h + 2 * m - 7}" width="32" height="7" rx="2" fill="#aeb4bf"/>`};
  if (c.kind === "tv") return {w: w + 20, h: h + 50, x: 10, y: 10, show: h + 50,
    svg: `<path d="M${w / 2 - 50} ${h + 48}h120M${w / 2 - 20} ${h + 20}l-10 27M${w / 2 + 40} ${h + 20}l10 27" stroke="#0e1015" stroke-width="5" fill="none"/><rect x="1" y="1" width="${w + 18}" height="${h + 18}" rx="5" fill="#0e1015" stroke="var(--body-hi)" stroke-width="2"/>`};
  return {w: 400, h: 590, x: 40, y: 34, show: 400,
    svg: `<rect x="2" y="2" width="396" height="586" rx="30" fill="var(--body)" stroke="var(--body-hi)" stroke-width="3"/><rect x="26" y="20" width="348" height="268" rx="9" fill="#05060a"/><path d="M84 326h28v28h28v28h-28v28H84v-28H56v-28h28z" fill="var(--body-lo)" stroke="var(--body-hi)" stroke-width="2"/>${[[316, 342], [342, 368], [290, 368], [316, 394]].map(([x, y]) => `<circle cx="${x}" cy="${y}" r="14.5" fill="var(--body-lo)" stroke="var(--body-hi)" stroke-width="2"/>`).join("")}<circle cx="120" cy="478" r="31" fill="var(--body-lo)" stroke="var(--body-hi)" stroke-width="3"/><circle cx="280" cy="478" r="31" fill="var(--body-lo)" stroke="var(--body-hi)" stroke-width="3"/><path d="M178 330h18M206 330h18" stroke="var(--body-hi)" stroke-width="7" stroke-linecap="round"/>`};
}

/* The game that is running: a worker draws it, this shows it and passes on
 * what is pressed. */
let fonts, keep = {};
class Stage {
  constructor(game, n, console_) {
    this.key = [game.id, n, console_.key].join("/");
    this.title = game.title; this.c = console_; this.said = []; this.played = null; this.ring = null;
    this.keep = keep[game.id] || (keep[game.id] = {slots: {}, best: null});
    this.el = document.createElement("div");
    this.el.className = "dev";
    const b = this.b = body(console_);
    this.el.innerHTML = `<svg class="body" viewBox="0 0 ${b.w} ${b.h}" aria-hidden="true">${b.svg}</svg><canvas tabindex="0" role="application" aria-label="${esc(game.title)}, running. ${console_.how === "touch" ? "Press it, or use the arrow keys and Enter." : "The arrow keys move, Enter presses."}"></canvas><div class="over" role="alert" hidden></div>`;
    this.canvas = this.el.querySelector("canvas");
    this.canvas.width = console_.w; this.canvas.height = console_.h + console_.bar;
    this.over = this.el.querySelector(".over");
    this.listen();
    this.url = `/game/${game.id}/${n}/game.wasm`;
    this.start();
  }
  async start() {
    this.end();
    this.over.hidden = true;
    if (fonts === undefined) fonts = await api("/fonts.json");
    if (!this.wasm) {
      const r = await fetch(this.url);
      if (!r.ok) { this.stopped("This version is not here any more."); return; }
      this.wasm = await r.arrayBuffer();
    }
    if (this.closed) return;
    this.worker = new Worker("/player-worker.js");
    this.worker.onmessage = m => this.hear(m.data);
    this.worker.onerror = () => this.stopped("The game could not be opened.");
    this.worker.postMessage({open: {wasm: this.wasm, w: this.c.w, h: this.c.h, fonts, keep: this.keep,
      keys: this.c.how === "keys", seed: 1 + Math.floor(Math.random() * 1e9)}});
    // A console ends a game that does not come back within three seconds. They
    // are counted while the page is looked at, from when the worker is there.
    this.here = this.waits = false; this.quiet = 0;
    this.watch = setInterval(() => {
      if (document.hidden || !this.here || !this.worker) return;
      if (this.waits) {
        this.quiet += 250;
        if (this.quiet > 3000) this.stopped("The game never came back from a loop. A console would have ended it.");
      } else { this.waits = true; this.quiet = 0; this.worker.postMessage({ping: 1}); }
    }, 250);
  }
  hear(d) {
    if (d.here) { this.here = true; return; }
    if (d.pong) { this.waits = false; return; }
    if (d.stopped) { this.stopped(d.stopped); return; }
    this.said = d.said; this.played = d.played; this.ring = d.ring;
    const c = this.canvas.getContext("2d");
    c.putImageData(new ImageData(new Uint8ClampedArray(d.frame), d.w, d.h), 0, this.c.bar);
    this.top(c);
    if (d.ring) {
      const [x, y, w, h] = d.ring, t = y + this.c.bar;
      c.strokeStyle = "#ffd600"; c.lineWidth = 3; c.strokeRect(x + 1.5, t + 1.5, w - 3, h - 3);
      c.strokeStyle = "#000"; c.lineWidth = 1; c.strokeRect(x + 3.5, t + 3.5, w - 7, h - 7);
    }
  }
  top(c) {
    const h = this.c.bar, k = h / 30;
    c.fillStyle = "#10143a"; c.fillRect(0, 0, this.c.w, h); c.fillStyle = "#2a3170"; c.fillRect(0, h - 1, this.c.w, 1);
    c.fillStyle = "#fff"; c.beginPath();
    [[6, 15], [17, 5], [28, 15], [25, 15], [25, 24], [9, 24], [9, 15]].forEach(([x, y], i) => i ? c.lineTo(x * k, y * k) : c.moveTo(x * k, y * k));
    c.fill();
    c.font = `600 ${Math.round(14 * k)}px sans-serif`; c.textBaseline = "middle"; c.fillText(this.title, 42 * k, h / 2);
  }
  stopped(why) {
    this.end();
    this.why = why;
    this.over.innerHTML = `<b>${esc(why)}</b><span class="row">${btn("again", "Start it again")}${btn("mendthis", ico("wrench") + "Mend it", "main", why)}</span>`;
    this.over.hidden = false;
  }
  listen() {
    const at = e => {
      const r = this.canvas.getBoundingClientRect();
      return [(e.clientX - r.left) * this.canvas.width / r.width, (e.clientY - r.top) * this.canvas.height / r.height - this.c.bar].map(Math.floor);
    };
    const send = m => { if (this.worker) this.worker.postMessage(m); };
    this.canvas.addEventListener("pointerdown", e => {
      const p = at(e);
      if (p[1] < 0) return;                               // the top bar is the console's, not the game's
      this.canvas.setPointerCapture(e.pointerId); this.canvas.focus(); send({down: p});
    });
    this.canvas.addEventListener("pointermove", e => { if (e.buttons) send({move: at(e)}); });
    for (const n of ["pointerup", "pointercancel"]) this.canvas.addEventListener(n, () => send({up: 1}));
    this.canvas.addEventListener("keydown", e => {
      const way = {ArrowLeft: "left", ArrowRight: "right", ArrowUp: "up", ArrowDown: "down"}[e.key];
      if (way) send({way});
      else if (e.key === "Enter" || e.key === " ") { if (!e.repeat) send({press: 1}); }
      else return;
      e.preventDefault();
    });
  }
  fit(w, h, narrow) {
    const b = this.b, crop = this.c.kind === "hand";
    let s = Math.min(w / b.w, h / b.show);
    if (s > 1 && !crop) s = Math.floor(s * 4) / 4;
    s = Math.max(s, .3);
    Object.assign(this.el.style, {width: b.w * s + "px", height: b.h * s + "px", alignSelf: crop ? "flex-start" : "", marginTop: crop ? (narrow ? 14 : 22) + "px" : ""});
    const at = {left: b.x * s + "px", width: this.canvas.width * s + "px"};
    Object.assign(this.canvas.style, at, {top: b.y * s + "px", height: this.canvas.height * s + "px"});
    Object.assign(this.over.style, at, {right: "auto", bottom: (b.h - b.y - this.canvas.height) * s + "px"});
  }
  end() {
    clearInterval(this.watch);
    if (this.worker) this.worker.terminate();
    this.worker = null;
  }
  close() { this.closed = true; this.end(); }
}
let stage = null;

/* ---- the screens ---- */

const at = () => location.hash.replace(/^#\/?/, "").split("/");
const game = () => S.games.find(g => g.id === at()[1]);
const go = to => { if (location.hash === "#/" + to) draw(); else location.hash = "#/" + to; };
const waiting = () => !!job;
const off = () => waiting() ? "disabled" : "";

function head(g, right = "") {
  return `<header class="top"><a class="mark" href="#/" aria-label="Braino! game maker: my games"><img src="/mark.svg" alt=""><span>Game maker</span></a>${g ? `<span class="bar"></span>${link("", ico("back") + "My games", "plain")}<span class="name">${esc(g.title)}</span>` : ""}<span class="gap"></span>${right}${btn("theme", ico("sun"), "plain", "", 'aria-label="Light or dark"')}</header>`;
}
const page = (html, cls = "") => `<main><div class="page ${cls}">${html}</div></main>`;
const logBox = () => `<details class="log" id="log"><summary>Everything it says</summary><pre tabindex="0">${esc(lines.slice(-400).join("\n"))}</pre></details>`;
const foot = () => `<footer class="foot"><span>Everything here stays on this computer.</span>${btn("log", "Everything it says", "plain")}</footer>`;

/* First start */
function ready() {
  const t = S.setup, writes = t.todo.filter(x => /huggingface/.test(x.from)), builds = t.todo.filter(x => !writes.includes(x));
  const sum = rows => size(rows.reduce((n, x) => n + x.bytes, 0));
  const places = [...new Set(builds.flatMap(x => x.from.split(", ")))];
  const all = `<details class="log" style="margin-top:14px"><summary>Every download, and whose it is</summary><pre>${t.todo.map(x => esc(`${x.what}, ${x.size}, from ${x.from}`)).join("\n")}</pre></details>`;
  if (job && job.id === undefined) {
    const p = job.progress || {}, n = p.total ? 100 * p.got / p.total : 0;
    const left = p.rate ? (p.total - p.got) / p.rate : 0;
    return head() + page(`<h1>Getting ready</h1><p style="margin-top:12px;font-size:18px">You can do something else meanwhile. Leave the game maker's window open.</p>
      <div class="card" style="margin-top:26px;display:grid;gap:18px"><div><div class="row end" style="margin-bottom:10px"><b>Step ${p.step || 1} of ${p.steps || 1}: ${esc(p.title || "looking at what is here")}</b><span class="muted">${p.file ? size(p.got) + " of " + size(p.total) : ""}</span></div>${bar(n, "This step")}</div>
      <p class="muted">${p.file ? (p.rate ? size(p.rate) + " a second" + (left > 5 ? ", " + long(left) + " to go for this file" : "") : "") : "Unpacking and putting in place."}</p></div>
      <div class="row" style="margin-top:22px">${btn("stop", ico("pause") + "Stop for now", "", "", job.stopping ? "disabled" : "")}<span class="muted">What is here stays here.</span></div>${logBox()}`, "narrow");
  }
  const broke = result && result.step === "ready" && !result.ok || result && result.stopped;
  const button = btn("setup", broke ? "Carry on" : `Download ${esc(t.total_size)}`, "main big", "", t.room ? "" : "disabled");
  return head() + page(`<h1>${broke ? "Carry on where it stopped" : "Get this computer ready"}</h1><p style="margin-top:12px;font-size:18px">${broke ? (result.why ? esc(result.why[0].toUpperCase() + result.why.slice(1)) + " " : "") + "Nothing has to be downloaded twice." : "The game maker writes your games on this computer, and nowhere else. For that it needs two things, once. After that it works without the internet."}</p>
    <div class="card" style="margin-top:26px;display:grid;gap:18px">${writes.length ? `<div class="row end keep"><div><h3>What writes the game</h3><p class="muted">${esc(S.model.name)}, from huggingface.co</p></div><b>${sum(writes)}</b></div>` : ""}${writes.length && builds.length ? '<div style="border-top:1px solid var(--line)"></div>' : ""}${builds.length ? `<div class="row end keep"><div><h3>What builds it</h3><p class="muted">A compiler and small tools, from ${esc(places.join(", "))}</p></div><b>${sum(builds)}</b></div>` : ""}</div>
    <div class="row" style="margin-top:24px">${button}<span class="muted">${esc(t.total_size)} to go: half an hour on a fast connection, longer on a slow one.<br>It takes ${esc(t.needs_size)} on the disk; ${esc(t.free_size)} are free.</span></div>
    <p class="wrong" style="margin-top:14px">${t.room ? "" : "There is not enough room on the disk. Make some, then start the game maker again."}</p>
    <p class="muted" style="margin-top:22px">You can stop at any time. It carries on from the same place.</p>${all}`, "narrow");
}

/* My games, and a new one */
function home() {
  return head() + page(`<div class="row end"><h1>My games</h1><div class="row">${btn("open", "Open a game file", "", "", off())}${link("new", "New game", "main")}</div></div>
    <div class="shelf eg" style="margin-top:26px;grid-template-columns:repeat(auto-fill,minmax(230px,1fr))">${S.games.map(g => {
      const v = g.versions.find(x => x.n === g.now);
      return `<div><button type="button" class="tile" style="--mat:var(--${esc(g.mat)})" data-do="go" data-arg="g/${g.id}">${thumb(g, v)}<b>${esc(g.title)}</b><span>${v ? `Version ${v.n}, ${when(v.when)}` : "Not built yet"}</span></button>${btn("remove", "Throw away", "plain", g.id, `${off()} aria-label="Throw away ${esc(g.title)}"`)}</div>`;
    }).join("")}</div>`) + foot();
}
const thumb = (g, v) => v && v.picture ? `<img class="thumb" src="/game/${g.id}/${v.n}/picture.png" alt="" width="320" height="210">` : `<span class="thumb" style="aspect-ratio:320/210"></span>`;

function start() {
  return head() + page(`${S.games.length ? link("", ico("back") + "My games", "plain") : ""}<h1><label for="idea" style="font-weight:inherit">What happens in your game?</label></h1>
    <div class="startbox" style="margin-top:20px"><textarea id="idea" placeholder="A tree has some apples on it. Three numbers stand below. Press the right one and a new tree comes. Ten trees make a round."></textarea><div class="row end"><span class="muted">What is on the screen, what the player presses, and when it ends.</span><span class="row">${S.games.length ? "" : btn("open", "Open a game file", "plain", "", off())}${btn("idea", "Next", "main big", "", off())}</span></div></div>
    <h2 style="margin-top:40px">Or start from a game that works, and change it</h2><div class="eg">${S.examples.map(e => `<button type="button" style="--mat:var(--${e.mat})" data-do="example" data-arg="${e.id}" ${off()}><img class="thumb" src="/example/${e.id}.png" alt="" width="320" height="210"><b>${esc(e.title)}</b><span>${esc(e.subtitle)}</span></button>`).join("")}</div>`) + foot();
}

/* The questions that matter, each in a picture. */
const FRAME = '<rect x="4" y="4" width="192" height="102" rx="8" fill="var(--sunk)" stroke="var(--edge)" stroke-width="2"/>';
const THREE = FRAME + [24, 78, 132].map((x, i) => `<rect x="${x}" y="36" width="44" height="38" rx="5" fill="var(--${i === 1 ? "act" : "surface"})" stroke="${i === 1 ? "#12141a" : "var(--edge)"}" stroke-width="2.2"/>`).join("");
const finger = (x, y) => `<circle cx="${x}" cy="${y}" r="11" fill="var(--act)" stroke="#12141a" stroke-width="2.5"/>`;
const ASKS = {
  drawing: ["Does the player draw?", "Yes, a line follows the finger", FRAME + '<path d="M40 82C58 20 78 22 82 60s22 28 40-6 24-24 36-6" fill="none" stroke="var(--blue)" stroke-width="7" stroke-linecap="round"/>' + finger(158, 48)],
  dragging: ["Does the player pull something along?", "Yes, it moves with the finger", FRAME + '<rect x="30" y="38" width="36" height="34" rx="5" fill="none" stroke="var(--edge)" stroke-width="2" stroke-dasharray="5 4"/><path d="M76 55h46" stroke="var(--ink)" stroke-width="3" stroke-dasharray="7 6"/><rect x="130" y="38" width="36" height="34" rx="5" fill="var(--blue)"/>' + finger(148, 60)],
  "quick-taps": ["Does the player have to be fast?", "Yes, faster than one press a second", FRAME + '<circle cx="52" cy="38" r="13" fill="none" stroke="var(--edge)" stroke-width="2" stroke-dasharray="4 4"/><circle cx="146" cy="36" r="13" fill="var(--blue)"/>' + finger(100, 74) + '<path d="M80 66l-9-7M100 56V45M120 66l9-7" stroke="var(--ink)" stroke-width="3"/>'],
  typing: ["Does the player type words?", "Yes, on a keyboard", FRAME + '<rect x="22" y="18" width="156" height="24" rx="4" fill="var(--surface)" stroke="var(--edge)" stroke-width="2"/><path d="M32 30h44" stroke="var(--ink)" stroke-width="5"/>' + [0, 1, 2, 3, 4, 5, 6, 7].map(i => `<rect x="${22 + i * 19.8}" y="54" width="16" height="16" rx="3" fill="var(--surface)" stroke="var(--edge)" stroke-width="2"/><rect x="${22 + i * 19.8}" y="76" width="16" height="16" rx="3" fill="var(--surface)" stroke="var(--edge)" stroke-width="2"/>`).join("")],
  colour: ["Is colour the only thing that tells them apart?", "Yes, only the colour", FRAME + '<circle cx="52" cy="55" r="20" fill="var(--red)"/><circle cx="100" cy="55" r="20" fill="var(--green)"/><circle cx="148" cy="55" r="20" fill="var(--blue)"/>'],
  nearby: ["Is it played on two consoles?", "Yes, each player holds one", FRAME + '<rect x="26" y="34" width="56" height="42" rx="5" fill="var(--blue)"/><rect x="118" y="34" width="56" height="42" rx="5" fill="var(--blue)"/><path d="M92 47q8 8 0 16M108 47q-8 8 0 16" fill="none" stroke="var(--ink)" stroke-width="3"/>'],
};
const NO = {drawing: "No, pressing is enough", dragging: "No, pressing is enough", "quick-taps": "No, there is time to think", typing: "No, pressing is enough", colour: "No, shapes or words do too", nearby: "No, on one"};
function questions() {
  if (!draft) { go("new"); return ""; }
  const others = S.needs.filter(n => !draft.ask.includes(n.word));
  const box = n => `<li><label><input type="checkbox" data-need="${n.word}" ${draft.needs.includes(n.word) ? "checked" : ""}> ${esc(n.question)}</label></li>`;
  return head() + page(`<p class="muted" style="font-weight:650">You wrote: "${esc(draft.idea.length > 90 ? draft.idea.slice(0, 88) + "..." : draft.idea)}"</p>
    ${draft.ask.map((w, i) => {
      const [q, yes, art] = ASKS[w], on = draft.needs.includes(w), pic = a => `<svg viewBox="0 0 200 110" aria-hidden="true">${a}</svg>`;
      return `<${i ? "h2" : "h1"} style="margin-top:${i ? 30 : 8}px" id="q-${w}">${q}</${i ? "h2" : "h1"}><div class="choice" style="margin-top:18px" role="group" aria-labelledby="q-${w}"><button type="button" aria-pressed="${on}" data-do="need" data-arg="${w}:1">${pic(art)}<b>${yes}</b></button><button type="button" aria-pressed="${!on}" data-do="need" data-arg="${w}:">${pic(THREE)}<b>${NO[w]}</b></button></div>`;
    }).join("")}
    ${draft.ask.length ? "" : '<h1 style="margin-top:8px">What is it called?</h1>'}
    <div class="card fields" style="margin-top:24px"><label>${draft.ask.length ? "What is it called?" : '<span class="unseen">What is it called?</span>'}<input id="title" type="text" maxlength="${S.limits.title_max}" placeholder="Letter Trail"></label>
    <p class="wrong" role="alert">${esc(draft.wrong)}</p></div>
    <h2 style="margin:30px 0 12px">These play it</h2><ul class="plays" id="plays">${(draft.plays || []).map(playsRow).join("")}</ul>
    <details class="log" style="margin-top:22px"><summary>The launcher's words, and anything else it needs</summary><p class="muted" style="margin-top:12px">These two lines go wherever the game goes, to everybody you give it to. Leave names and places out of them.</p><div class="fields" style="margin-top:12px"><label>Under its name<input id="subtitle" type="text" maxlength="${S.limits.subtitle_max}"></label><label>One line about it<input id="blurb" type="text" maxlength="${S.limits.blurb_shown}"></label></div><ul class="ticks">${others.map(box).join("")}</ul></details>
    <div class="row end" style="margin-top:24px">${link("new", ico("back") + "Back", "plain")}<span class="row"><span class="muted">${S.usual ? "It usually takes about " + long(S.usual) + " on this computer." : "The first one can take an hour. You can play a small game while you wait."}</span>${btn("make", "Make it", "main big", "", off())}</span></div>`, "asks");
}
const playsRow = k => `<li class="${k.plays ? "" : "no"}">${k.plays ? ico("check") : ico("cross")}${esc(k.name)}${k.plays ? "" : ": " + esc(k.lacks.join(", ").toLowerCase()) + " is missing"}</li>`;
async function whoPlays() {
  const r = await api("/api/who-plays", {needs: draft.needs});
  if (draft && r.kinds) { draft.plays = r.kinds; if ($("plays")) $("plays").innerHTML = r.kinds.map(playsRow).join(""); }
}

/* The workspace: the game large, and the strip of its versions under it */
const ACTS = [["every", "grid", "Try every console"], ["card", "sd", "Put it on a card"], ["share", "share", "Share it"]];
const PH = "One thing at a time works best. For example: make the apples bigger.";
const pickers = () => S.consoles.map(c => `<button type="button" aria-pressed="${c.key === shape}" data-do="shape" data-arg="${c.key}" title="${esc(c.devices.join(", "))}">${kico(c)}<span>${esc(c.name)}</span></button>`).join("");
const writing = g => job && job.id === g.id && job.request !== undefined;

function banner(g) {
  const r = result;
  if (!r || r.id !== g.id || r === dismissed || job) return "";
  const x = btn("dismiss", "Good", "plain");
  if (r.stopped) return `<div class="banner" role="status"><span></span><div><b>Stopped.</b> Your game is as it was.</div>${x}</div>`;
  if (r.step === "made" || r.step === "changed") {
    if (!r.ok) return `<div class="banner" role="alert"><span class="tag bad">${ico("cross")}</span><div><b>The new version did not work, so version ${g.now} is still your game.</b><br><span>${esc((r.plain || [r.why || r.error]).slice(0, 2).join(" "))}${(r.rounds || []).length > 1 ? " It tried " + plural(r.rounds.length, "time") + "." : ""}</span></div><span class="row">${btn("retry", ico("wrench") + "Try again", "main")}${btn("dismiss", "Leave it")}</span></div>`;
    if ((r.kept || []).length) return `<div class="banner" role="alert"><span class="tag bad">${ico("cross")}</span><div><b>Version ${r.version} is ready, but something you kept a check on has changed.</b><br><span>${r.kept.map(c => esc(c.say) + ": " + esc(c.why)).join("<br>")}</span></div><span class="row">${btn("mendkept", ico("wrench") + "Mend it", "main")}${btn("dropkept", "It is right now")}</span></div>`;
    const broke = r.rounds.length - 1;
    return `<div class="banner good" role="status"><span class="tag good">${ico("check")}</span><div><b>Version ${r.version} is ready.</b>${broke ? " It broke " + (broke === 1 ? "once" : plural(broke, "time")) + " on the way, and that is mended." : ""}${g.kept.length ? " All your checks still hold." : ""}${r.untried ? " It has not been opened yet: " + esc(r.untried) : ""}</div>${x}</div>`;
  }
  return "";
}
function progress() {
  const p = job.progress || {}, order = ["read", "write", "build", "try"], now = Math.max(0, order.indexOf(p.stage));
  const n = job.usual ? Math.min(95, 100 * job.seconds / job.usual) : [4, 12 + 70 * (p.done || 0), 86, 92][now];
  const names = ["Reads what you said", "Writes the new version", "Builds it", "Plays it on every console"];
  return `<ul class="steps">${names.map((t, i) => step(i < now ? "done" : i === now ? "now" : "", t)).join("")}</ul>${bar(n, "How far it is")}<span class="muted small">${long(job.seconds).replace(/^a/, "A")} so far${job.usual ? ", usually about " + long(job.usual) : ". The first time, nothing says how long it takes; an hour is usual"}. You can go on playing.</span>`;
}
function workspace(g) {
  const shown = showing || g.now, top = Math.max(...g.versions.map(v => v.n), 0);
  const acts = ACTS.map(a => link(`g/${g.id}/${a[0]}`, ico(a[1]) + a[2])).join("") + btn("keep", ico("list") + "Keep a check");
  const frames = g.versions.map((v, i) => `${i ? `<span class="join" aria-hidden="true">${ico("arrow")}</span>` : ""}<div class="framebox"><button type="button" class="frame ${v.n === shown ? "now" : ""}" ${v.n === shown ? 'aria-current="true"' : ""} data-do="version" data-arg="${v.n}"><span class="pic">${thumb(g, v)}</span><span class="n">Version ${v.n}${v.n === shown ? ", playing" : ""}</span><span class="said" title="${esc(v.said)}">${esc(v.said)}</span></button>${v.n === shown && v.n !== g.now ? btn("goback", ico("undo") + "Go back to this one", "back", v.n, off()) : ""}</div>`).join("");
  const box = writing(g)
    ? `<div class="dash workbox"><div><h2>Making version ${top + 1}</h2><p class="said" style="margin-top:4px;font-weight:500">"${esc(job.request)}"</p></div><div id="progress" style="display:contents">${progress()}</div><span class="row" style="justify-content:flex-end">${btn("log", "What it says", "plain")}${btn("stop", ico("stop") + (job.stopping ? "Stopping" : "Stop"), "", "", job.stopping ? "disabled" : "")}</span></div>`
    : `<div class="dash nextframe"><label for="say">What is different in version ${top + 1}?</label><textarea id="say" placeholder="${PH}" ${off()}></textarea>${btn("change", "Make it", "main big", "", off())}</div>`;
  return head(g) + `<main><h1 class="unseen">${esc(g.title)}</h1>${banner(g)}<div class="wsB"><div class="stage" style="--mat:var(--${esc(g.mat)})" id="stage"><div class="pick" role="group" aria-label="Which console">${pickers()}</div><div class="acts">${acts}</div>${S.fonts ? "" : '<p class="nofont">A bar stands where a word is: the letters come with the download.</p>'}</div>
    <div class="narrowbar"><select aria-label="Which console" data-shape>${S.consoles.map(c => `<option value="${c.key}" ${c.key === shape ? "selected" : ""}>${esc(c.name)}</option>`).join("")}</select>${acts}</div>
    <div class="strip" id="strip" role="group" aria-label="Versions of your game">${frames}<span class="join last" aria-hidden="true">${ico("arrow")}</span>${box}</div></div></main>`;
}

/* Every console */
function every(g) {
  const got = S.saved["preview_" + g.id], here = got && got.version === g.now && got.own;
  const back = link("g/" + g.id, ico("back") + "Back to the game");
  if (!here) return head(g) + page(`<div class="row end"><div><h1>On every console</h1><p style="margin-top:8px">${job ? "It is being opened and pressed on each one." : "It has not been tried on them yet."}</p></div>${back}</div><div class="row" style="margin-top:24px">${job ? bar(50, "Trying") : btn("try", "Try every console", "main big")}</div>${logBox()}`);
  const bad = here.runs.filter(r => r.problems.length), plays = here.runs.filter(r => r.result === "played");
  const more = got.problems.concat(got.faults || []);
  return head(g) + page(`<div class="row end"><div><h1>${here.fault ? "It was not opened" : bad.length ? `${plays.length} of ${here.runs.length} play it` : "On every console"}</h1><p style="margin-top:8px">${here.fault ? esc(here.fault) : bad.length ? esc(bad[0].name) + ": " + esc(bad[0].problems[0]) : `Version ${g.now} was opened and pressed on each one.`}</p></div><span class="row">${back}${btn("try", "Try again", "", "", off())}${bad.length ? btn("mendevery", ico("wrench") + "Mend it", "main", "", off()) : ""}</span></div>
    <div class="all">${here.runs.map(r => `<div class="one ${r.problems.length ? "failed" : ""}"><div class="mat" style="--mat:var(--${esc(g.mat)})">${r.result === "dimmed" ? `<b style="color:#fff">Shown dimmed</b>` : `<img src="/game/${g.id}/try/${r.key}.png?${g.now}" alt="${esc(g.title)} on ${esc(r.name)}">`}</div><div class="txt"><div class="row end"><h2 style="font-size:16px">${esc(r.name)}</h2>${r.problems.length ? `<span class="tag bad">${ico("cross")}Needs mending</span>` : r.result === "dimmed" ? '<span class="tag">Not for this one</span>' : `<span class="tag good">${ico("check")}Plays</span>`}</div><span class="muted small">${r.problems.length ? r.problems.map(esc).join(" ") : r.result === "dimmed" ? "It has no " + esc(r.lacks.join(", ").toLowerCase()) + "." : (r.how === "touch" ? "Tapped " : "Pressed with the arrows ") + plural(r.presses, "time") + "."}</span><span class="muted small">${esc(r.devices.filter(d => !d.includes("no profile of its own")).join(", "))}</span></div></div>`).join("")}</div>
    ${here.checks.length ? `<h2 style="margin-top:30px">Your checks</h2><ul class="checks">${here.checks.map(c => `<li>${c.ok ? `<span class="tag good">${ico("check")}Holds</span>` : `<span class="tag bad">${ico("cross")}Changed</span>`}<span><b>${esc(c.say)}</b>${c.why ? "<br>" + esc(c.why) : ""}</span></li>`).join("")}</ul>` : ""}
    ${S.pc_build ? `<h2 style="margin-top:30px">In the console's own program</h2><p class="muted" style="margin:6px 0 12px">It opens in a window of its own. The arrow keys are the d-pad, Enter presses, Backspace goes Home.</p><div class="row">${S.shapes.map(s => btn("window", esc(s.size) + " " + esc(s.devices[0]), "", s.key)).join("")}</div><p id="window" role="status" class="muted" style="margin-top:8px"></p>` : ""}
    ${more.length ? `<details class="log" style="margin-top:22px" ${got.problems.length ? "open" : ""}><summary>What the console's own program said</summary><pre>${esc(more.join("\n\n"))}</pre></details>` : ""}
    <p class="muted" style="margin-top:22px">${g.room ? `It takes ${g.room}% of the room a console gives a game. ` : ""}This is the game maker's own player, not a console: a real one's colours are less exact, it is slower, and a finger is less exact than a mouse. Try it on one before you give it away.</p>`) + foot();
}

/* The card */
const sd = c => `<svg viewBox="0 0 46 58" aria-hidden="true"><path d="M3 3h27l13 13v39H3z" fill="${c}" stroke="var(--ink)" stroke-width="2.5" stroke-linejoin="round"/><path d="M12 11v9M20 11v9M28 13v7" stroke="var(--ink)" stroke-width="3"/></svg>`;
function card(g) {
  if (done && done.id === g.id) return head(g) + page(`<span class="tag good" style="font-size:16px">${ico("check")}Written and read back</span><h1 style="margin-top:6px">${esc(g.title)} is on the card</h1>
    <ol class="after" style="font-size:18px;margin-top:26px"><li><span><b>Take the card out</b> and put it in the console. On a Raspberry Pi, use a USB card reader and start the Pi again.</span></li><li><span><b>Choose the administrator</b> on the console. New games show up for them only.</span></li><li><span><b>Give it to a player:</b> Profiles, the pencil beside the player, then tick ${esc(g.title)}.</span></li></ol>
    <div class="row" style="margin-top:30px">${link("g/" + g.id, "Back to the game", "main")}${btn("othercard", "Another card")}</div>`, "narrow");
  const rows = cards || [], sel = rows.find(c => c.at === cardAt);
  return head(g) + page(`<h1>Put it on a card</h1><p style="margin-top:10px;font-size:18px">${rows.length ? "Choose the card." : "Put a microSD card in this computer. It shows up here by itself."}</p>
    <div class="cards">${rows.map(c => {
      const has = c.games.includes(g.id), n = c.games.length;
      return `<button type="button" class="sd" aria-pressed="${c.at === cardAt}" data-do="pickcard" data-arg="${esc(c.at)}">${sd(c.at === cardAt ? "#ffd600" : "var(--surface)")}<span><b style="font-size:18px">${esc(c.name)} (${esc(c.at.replace(/\\$/, ""))})</b><br><span class="muted">${size(c.free)} free. ${has ? "It has this game; the new version takes its place and the scores stay." : n ? "It has " + plural(n, "game") + " already; " + (n === 1 ? "it stays." : "they stay.") : "What is on it stays."}</span></span>${c.fits ? "" : `<span class="tag bad">${esc(c.kind)}, not FAT32</span>`}</button>`;
    }).join("")}</div>
    <p class="wrong" id="cardwrong" role="alert"></p>
    <div class="row" style="margin-top:14px">${sel ? btn("write", "Put it on " + esc(sel.name), "main big", "", sel.fits ? "" : "disabled") : ""}<a class="btn plain" href="/save/${g.id}-card.zip" download>Save it as a zip instead</a></div>
    <p class="muted" style="margin-top:20px">Only the folder <b>apps/${g.id}</b> is written. Unzipped at the top of a FAT32 card, the zip does the same.${g.needs.length ? " A console without " + esc(S.needs.filter(n => g.needs.includes(n.word)).map(n => n.label.toLowerCase()).join(", ")) + " shows this game dimmed." : ""}</p>`, "narrow");
}

/* Sharing, and offering it to everyone */
function sharing(g) {
  return head(g) + page(`${link("g/" + g.id, ico("back") + "Back to the game", "plain")}<h1 style="margin-top:10px">Share ${esc(g.title)}</h1><div class="card" style="margin-top:24px;display:grid;gap:12px"><h2>Give it to somebody</h2><p>One file with the whole game in it: its name, its C code, the game built, a picture${g.kept.length ? ", and your checks with the words you gave them" : ""}. What you typed to have it made is not put in it, but the C code is as the model wrote it: look through that first if you typed something private. The launcher's words go along: &ldquo;${esc(g.subtitle)}&rdquo; and &ldquo;${esc(g.blurb)}&rdquo; They open it in their own game maker and can play it, change it or put it on a card.</p><div><a class="btn main" href="/save/${g.id}.braino-game" download>Save ${g.id}.braino-game</a></div></div>
    <div class="card" style="margin-top:18px;display:grid;gap:12px"><h2>Offer it to everyone</h2><p>Your game can become one of the games Braino! offers. Somebody reads it first. You see the terms before anything is packed, and nothing is sent from here.</p><div>${link("g/" + g.id + "/offer", "Read the terms")}</div></div>`, "narrow");
}
let terms = null;
function offer(g) {
  if (!terms) api("/api/terms").then(t => { terms = t; draw(); });
  const got = S.saved["checks_" + g.id], ran = got && S.saved["checked_" + g.id], rows = ran ? got : S.checks;
  const r = result && result.id === g.id && result.step === "submit" && !job ? result : null;
  const row = c => `<li>${c.ok === undefined ? '<span class="tag">To do</span>' : c.ok ? `<span class="tag good">${ico("check")}Passed</span>` : c.ok === null ? '<span class="tag">Not run here</span>' : `<span class="tag bad">${ico("cross")}Not yet</span>`}<span><b>${esc(c.title)}</b><br><span class="muted">${esc(c.detail)}</span></span>${c.ok === false ? `<pre>${esc(c.output)}</pre>` : ""}</li>`;
  const sent = !r ? "" : !r.ok ? `<p class="wrong" role="alert">${esc(r.why)}</p>` : r.zip
    ? `<h2 style="margin-top:26px">It is packed. Nothing has been sent.</h2><pre class="path">${esc(r.zip)}</pre><ol>${r.steps.map(s => `<li>${esc(s)}</li>`).join("")}</ol>`
    : `<h2 style="margin-top:26px">It is ready. Nothing has been sent.</h2><p>It is on the branch <code>${esc(r.branch)}</code>. These two commands send it${/Windows/.test(navigator.userAgent) ? ", typed in PowerShell" : ""}; the second needs GitHub's <code>gh</code>.</p>${r.send.map(c => `<pre class="path">${esc(c)}</pre>`).join("")}<p class="muted">The words of the pull request are in <code>${esc(r.body_file)}</code>.</p>`;
  return head(g) + page(`${link("g/" + g.id + "/share", ico("back") + "Share", "plain")}<h1 style="margin-top:10px">Offer ${esc(g.title)} to everyone</h1>
    <h2 style="margin:24px 0 10px">The terms</h2><div class="terms" tabindex="0">${terms ? esc(terms.text.replace(/([^\n])\n(?=[^\s*#>-])/g, "$1 ")) : "Reading them..."}</div>
    ${terms ? `<p class="muted small" style="margin-top:6px">From ${esc(terms.source)}, which you can also <a href="${esc(terms.url)}" target="_blank" rel="noopener">read on GitHub</a>.</p><p style="margin-top:14px"><label style="display:flex;gap:10px"><input type="checkbox" id="accept"> ${esc(terms.box)}</label></p>` : ""}
    <div class="row" style="margin-top:18px">${btn("submit", "Get it ready", "main big", "", off())}${btn("checks", "Run the checks only", "", "", off())}<span class="muted">${job ? "Working: " + esc(job.name) : "Both build the game from its C code, which takes a few minutes."}</span></div>${sent}
    <ul class="checks">${rows.slice(0, 4).concat(rows.slice(4).filter(c => c.ok === false)).map(row).join("")}</ul>
    <details class="log" style="margin-top:14px"><summary>${plural(rows.length - 4, "check")} of the project itself${ran ? ", " + rows.slice(4).filter(c => c.ok).length + " passed" : ""}</summary><ul class="checks">${rows.slice(4).map(row).join("")}</ul></details>${logBox()}`);
}

/* ---- drawing it ---- */

let lastScreen = "";
function draw() {
  if (!S) return;
  const [a, id, sub] = at(), g = a === "g" ? game() : null;
  let html;
  if (!S.setup.ready) html = ready();
  else if (a === "g" && !g) { go(""); return; }
  else if (g) html = (sub === "every" ? every : sub === "card" ? card : sub === "share" ? sharing : sub === "offer" ? offer : workspace)(g);
  else if (a === "ask") html = questions();
  else html = a === "new" || !S.games.length ? start() : home();
  if (!html) return;

  const app = $("app"), screen = [a, id, sub].join("/"), same = screen === lastScreen;
  const focus = document.activeElement, strip = same && $("strip") ? $("strip").scrollLeft : -1;
  const place = focus && app.contains(focus) ? focus : null;
  const find = place && (place.id ? "#" + place.id : place.dataset.do ? `[data-do="${place.dataset.do}"][data-arg="${CSS.escape(place.dataset.arg)}"]`
    : place === (stage && stage.canvas) ? "canvas" : place.getAttribute("href") ? `a[href="${place.getAttribute("href")}"]` : null);
  const sel = place && /TEXTAREA|INPUT/.test(place.tagName) && place.type !== "checkbox" ? [place.selectionStart, place.selectionEnd] : null;
  const open = [...app.querySelectorAll("details")].map(d => d.open);
  if (stage) stage.el.remove();
  app.innerHTML = html;
  for (const f of app.querySelectorAll("textarea,input[type=text]")) if (typed[f.id] !== undefined) f.value = typed[f.id];
  if (same) app.querySelectorAll("details").forEach((d, i) => { d.open = d.open || open[i]; });
  document.title = (g ? g.title + " - " : "") + "Braino! game maker";

  const wants = S.setup.ready && g && !sub ? [g.id, showing || g.now, shape].join("/") : "";
  if (stage && stage.key !== wants) { stage.close(); stage = null; }
  if (wants && !stage && (showing || g.now)) stage = new Stage(g, showing || g.now, S.consoles.find(c => c.key === shape));
  if (stage) { $("stage").append(stage.el); place_stage(); }
  if ($("strip")) $("strip").scrollLeft = strip >= 0 ? strip : 1e6;
  const h = app.querySelector("h1"), top = () => { if (h) h.focus({preventScroll: true}); };
  if (h) { h.tabIndex = -1; h.style.outline = "none"; }
  if (same && place) {
    const f = find && app.querySelector(find);
    if (f) { f.focus({preventScroll: true}); if (sel && f.setSelectionRange) f.setSelectionRange(sel[0], sel[1]); }
    if (document.activeElement !== f) top();         // what had the keyboard is gone, or off just now
  }
  else if (!same && lastScreen) { top(); scrollTo(0, 0); }
  lastScreen = screen;
}
function place_stage() {
  if (!stage || !$("stage")) return;
  const el = $("stage"), wide = innerWidth > 900;
  stage.el.style.display = "none";
  const w = el.clientWidth, h = el.clientHeight;
  stage.el.style.display = "";
  stage.fit(w - (wide ? 480 : 40), h - 40, !wide);
}

/* ---- what the buttons do ---- */

const idNow = () => at()[1];
const mend = words => ask("/api/change", {id: idNow(), request: words});
const DO = {
  close: () => $("box").close(),
  go: to => go(to),
  theme() {
    const dark = document.documentElement.dataset.theme ? document.documentElement.dataset.theme === "dark" : matchMedia("(prefers-color-scheme:dark)").matches;
    document.documentElement.dataset.theme = dark ? "light" : "dark";
    try { localStorage.theme = document.documentElement.dataset.theme; } catch (e) { /* not kept then */ }
  },
  log: () => dialog(`<h2>Everything it says</h2><pre class="path" id="said" tabindex="0" style="max-height:60vh;overflow:auto">${esc(lines.join("\n") || "Nothing yet.")}</pre><div class="row">${btn("close", "Close", "main")}</div>`),
  setup: () => ask("/api/setup", {}),
  stop: () => ask("/api/stop", {}),
  example: async id => { if (await ask("/api/example", {example: id})) busyBox("Opening it"); },
  open() {
    const f = document.createElement("input");
    f.type = "file"; f.accept = ".braino-game";
    f.onchange = async () => { if (f.files[0] && await ask("/api/open", await f.files[0].arrayBuffer())) busyBox("Opening it"); };
    f.click();
  },
  async idea() {
    const idea = (typed.idea || "").trim();
    if (!idea) { tell("What happens in it?", "Say it in a sentence or two, or start from one of the games below."); return; }
    const w = await api("/api/words", {idea});
    if (!draft || draft.idea !== idea) {
      draft = {idea, ask: w.questions, needs: w.questions.slice(), wrong: ""};
      typed.subtitle = w.subtitle; typed.blurb = w.blurb;
    }
    go("ask"); whoPlays();
  },
  need(arg) {
    const [w, yes] = arg.split(":");
    draft.needs = draft.needs.filter(x => x !== w).concat(yes ? [w] : []);
    draw(); whoPlays();
  },
  async make() {
    const extra = S.needs.filter(n => n.extra).map(n => n.word);
    const spec = {idea: draft.idea, title: (typed.title || "").trim(), subtitle: (typed.subtitle || "").trim(), blurb: (typed.blurb || "").trim(),
      needs: draft.needs.filter(w => !extra.includes(w)), better_with: draft.needs.filter(w => extra.includes(w))};
    const p = spec.title ? (await api("/api/check-words", {spec})).problems : ["Give it a name first."];
    draft.wrong = p.join(" ");
    if (p.length) { draw(); $("title").focus(); return; }
    if (await ask("/api/new", {spec})) busyBox("Putting the first pieces in place");
  },
  shape: key => { shape = key; draw(); },
  version: n => { dismissed = result; showing = +n === game().now ? 0 : +n; draw(); },
  goback: async n => { if (await ask("/api/go-back", {id: idNow(), n: +n})) { showing = 0; draw(); } },
  async change() {
    const say = (typed.say || "").trim();
    if (!say) { $("say").focus(); return; }
    if (await mend(say)) { typed.say = ""; showing = 0; draw(); }
  },
  retry: () => mend(result.step === "made" ? S.games.find(g => g.id === idNow()).idea : result.request),
  dismiss: () => { dismissed = result; draw(); },
  again: () => stage.start(),
  mendthis: why => mend("Mend this: when it is played, it stops. " + why),
  mendkept: () => mend("Mend this, and change nothing else. " + result.kept.map(c => c.say + ". " + c.why).join(" ")),
  async dropkept() {
    const g = game(), gone_ = result.kept.map(c => c.say);
    for (const c of g.kept.filter(c => gone_.includes(c.say))) if (!await ask("/api/keep", {id: g.id, drop: c})) return;
    dismissed = result; draw();
  },
  keep() {
    const g = game(), p = stage && stage.played, said = [...new Set(stage ? stage.said : [])];
    const pressed = p ? p.presses.map(x => x.on || "a spot").slice(-8) : [];
    const kept = g.kept.map((c, i) => `<li class="row end"><span>${esc(c.say)}</span>${btn("unkeep", "Take it away", "plain", i)}</li>`).join("");
    DO.kept_now = p && {seed: p.seed, presses: p.presses.map(x => Object.assign({}, x)), after: p.after};
    dialog(`<h2>Keep a check</h2><p>Play up to something that must always work. After every change it is pressed again in the same way, and you are told if it no longer comes out the same.</p>
      ${p && p.presses.length && said.length ? `<div class="fields" style="margin-top:16px"><p><b>You pressed</b> ${pressed.map(x => esc(x)).join(", then ")}.</p><div><b>The screen has to say</b><ul class="ticks">${said.map((w, i) => `<li><label><input type="checkbox" data-word="${esc(w)}" ${i < 2 ? "checked" : ""}> ${esc(w)}</label></li>`).join("")}</ul></div><label>What does this show?<input type="text" id="checksay" maxlength="100" placeholder="A right answer gives a point"></label><p class="wrong" id="checkwrong" role="alert"></p></div>
      <div class="row">${btn("keepit", "Keep it", "main", "", off())}${btn("close", "Not now", "plain")}</div>` : `<p class="muted" style="margin-top:14px">Nothing has been pressed yet since the game started.</p><div class="row">${btn("close", "OK", "main")}</div>`}
      ${kept ? `<h2 style="margin-top:24px">Kept with this game</h2><ul class="ticks">${kept}</ul>` : ""}`);
  },
  async keepit() {
    const sees = [...document.querySelectorAll("[data-word]")].filter(b => b.checked).map(b => b.dataset.word), say = $("checksay").value.trim();
    if (!say || !sees.length) { $("checkwrong").textContent = say ? "Tick at least one thing the screen has to say." : "Say in a few words what this shows."; return; }
    const g = game();
    if (await ask("/api/keep", {id: g.id, add: Object.assign({say, sees}, DO.kept_now)})) $("box").close();
  },
  async unkeep(i) {
    const g = game();
    if (await ask("/api/keep", {id: g.id, drop: g.kept[+i]})) DO.keep();
  },
  try: () => ask("/api/preview", {id: idNow()}),
  mendevery() {
    const own = S.saved["preview_" + idNow()].own;
    const words = [...new Set(own.runs.flatMap(r => r.problems.map(p => `On a screen of ${r.w} by ${r.h}: ${p}`)))];
    mend("Mend this, and change nothing else. " + words.slice(0, 4).join(" ")).then(ok => { if (ok) go("g/" + idNow()); });
  },
  async window(key) {
    $("window").textContent = "Opening it...";
    const r = await api("/api/play", {id: idNow(), shape: key});
    if ($("window")) $("window").textContent = r.error || "It is open. Close its window when you are done.";
  },
  pickcard: where => { cardAt = where; draw(); },
  othercard: () => { done = null; cards = null; draw(); look(); },
  async write() {
    const id = idNow(), r = await api("/api/card", {id, at: cardAt});
    if (r.error) { $("cardwrong").textContent = r.error; return; }
    done = {id}; draw();
  },
  submit: () => $("accept") && $("accept").checked ? ask("/api/submit", {id: idNow(), accepted: true}) : tell("The terms first", "Read the terms, and tick the box under them if you accept them."),
  checks: () => ask("/api/checks", {id: idNow()}),
  remove(id) {
    const g = S.games.find(x => x.id === id);
    dialog(`<h2>Throw ${esc(g.title)} away?</h2><p>All its versions are deleted from this computer. A card it is on keeps it.</p><div class="row">${btn("close", "Keep it", "main")}${btn("removeit", "Throw it away", "", id)}</div>`);
  },
  removeit: async id => { $("box").close(); await ask("/api/remove", {id}); },
};
const busyBox = words => dialog(`<h2>${words}</h2><p>A moment.</p>`);

document.addEventListener("click", e => {
  const b = e.target.closest("[data-do]");
  if (b && !b.disabled) DO[b.dataset.do](b.dataset.arg);
});
document.addEventListener("input", e => { if (e.target.id && e.target.type !== "checkbox") typed[e.target.id] = e.target.value; });
document.addEventListener("change", e => {
  const t = e.target;
  if (t.dataset.shape !== undefined) DO.shape(t.value);
  if (t.dataset.need) { draft.needs = draft.needs.filter(x => x !== t.dataset.need).concat(t.checked ? [t.dataset.need] : []); whoPlays(); }
});
document.addEventListener("keydown", e => { if (e.key === "Enter" && (e.ctrlKey || e.metaKey) && e.target.id === "say") DO.change(); });
addEventListener("hashchange", () => { showing = 0; if (at()[2] !== "card") done = null; draw(); look(); });
addEventListener("resize", place_stage);

/* The card in this computer, looked for while its page is up. */
let looking = 0;
async function look() {
  clearTimeout(looking);
  if (at()[2] !== "card" || done) return;
  const was = JSON.stringify(cards);
  try { cards = (await api("/api/cards")).cards; } catch (e) { /* the page says so below */ }
  if (cards && !cards.some(c => c.at === cardAt)) cardAt = cards.length === 1 ? cards[0].at : "";
  if (JSON.stringify(cards) !== was && at()[2] === "card") draw();
  looking = setTimeout(look, 2500);
}

/* What it is doing, once a second. */
async function poll() {
  try {
    const n = asked, r = await api("/api/log?since=" + next), was = job, came = r.next < next;
    if (n !== asked) return;           // it is older than what the page knows by now
    if (came) { lines = []; next = 0; } else { lines = lines.concat(r.lines).slice(-3000); next = r.next; }
    job = r.job;
    if (gone) { gone = false; $("box").close(); await refresh(); }
    if (was && !job) {
      await refresh();
      const f = result || {};
      if (["example", "opened"].includes(f.step) || f.step === undefined && !f.ok && $("box").open) $("box").close();
      if (f.step === "example" || f.step === "opened") { if (f.ok) go("g/" + f.id); else tell("That did not work", f.why); }
      else if (!f.ok && f.why && !["made", "changed", "submit", "ready"].includes(f.step)) tell("That did not work", f.why);
      $("says").textContent = f.stopped ? "Stopped." : f.ok ? (f.version ? `Version ${f.version} is ready.` : "Done.") : "It did not work.";
    } else if (!was && job) await refresh();
    else if (job) {
      if (job.request !== undefined && job.id && !was.id) {        // a new game has its place: go there
        $("box").close(); typed.idea = typed.title = ""; draft = null; await refresh(); go("g/" + job.id);
      } else if (!S.setup.ready) draw();
      else if ($("progress")) $("progress").innerHTML = progress();
      const stage_ = (job.progress || {}).stage;
      if (stage_ && stage_ !== ((was || {}).progress || {}).stage) $("says").textContent = {read: "It is reading.", write: "It is writing.", build: "It is building.", try: "It is playing it."}[stage_] || "";
    }
    for (const pre of document.querySelectorAll("#log pre, #said")) {
      const end = pre.scrollTop + pre.clientHeight >= pre.scrollHeight - 30, text = lines.slice(-400).join("\n");
      if (pre.textContent !== text) { pre.textContent = text; if (end) pre.scrollTop = pre.scrollHeight; }
    }
  } catch (e) {
    if (e instanceof TypeError && !gone) { gone = true; dialog("<h2>The game maker has stopped</h2><p>Start it again, and this page carries on. Your games are kept.</p>"); }
    else if (!gone) throw e;
  } finally { setTimeout(poll, 1000); }
}

try { if (localStorage.theme) document.documentElement.dataset.theme = localStorage.theme; } catch (e) { /* the system's own then */ }
refresh().then(() => { poll(); look(); });
