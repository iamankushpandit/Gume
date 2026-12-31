// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The talking page, walked in a browser with nobody watching.
 *
 *     node tools/game_maker/walk_page.js [--out <folder>] [--only <word>] [--slow]
 *     node tools/game_maker/walk_page.js --live [--engine <folder>] ...
 *
 * It starts the page's own server with the storyboard's talks (talk_server.py
 * --replay), opens the page in Chrome or Chromium on a laptop and on a phone,
 * light and dark, and presses what a person presses: both storyboard games
 * from the first word to the card, and every other moment. After each screen it
 * checks what a machine can: nothing wider than the window, every control has a
 * name and is big enough for a finger, every word stands out from what is
 * behind it, no error, and not one request to any other address. With --out it
 * keeps a picture of every screen, which is for a person to look at.
 *
 * --live walks the real talk instead, with the stand-ins for the AI and for the
 * voice and a folder that stands for a card. With the engine's images in
 * .game-maker/engine, or in the folder named, the game in the page is the real
 * one, and what is on the "card" at the end is looked at.
 *
 * --live --console <folder> plays the whole game in a whole console: the PC
 * build for a browser (host/web/), braino-web.js and .wasm.
 * --live --no-ai walks it with no AI at all, which the talk has to work without;
 * --live --model default walks it with the model of model.py, which is slow.
 *
 * BRAINO_CHROME names the browser when it is not where it usually is.
 */

import {createHash} from "node:crypto";
import {spawn} from "node:child_process";
import {existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, statSync, rmSync, writeFileSync} from "node:fs";
import {createServer} from "node:net";
import {tmpdir} from "node:os";
import {dirname, join} from "node:path";
import {fileURLToPath} from "node:url";

const HERE = dirname(fileURLToPath(import.meta.url));
const arg = name => { const i = process.argv.indexOf("--" + name); return i < 0 ? null : process.argv[i + 1]; };
const OUT = arg("out"), ONLY = arg("only"), SLOW = process.argv.includes("--slow"), LIVE = process.argv.includes("--live"), WHERE = process.argv.includes("--where");
const ENGINE = arg("engine") || join(HERE, "../../.game-maker/engine"), REAL = existsSync(ENGINE) && readdirSync(ENGINE).some(f => /^bge-.*\.wasm$/.test(f));
const wait = ms => new Promise(r => setTimeout(r, ms));
const freePort = () => new Promise(r => { const s = createServer().listen(0, "127.0.0.1", () => { const {port} = s.address(); s.close(() => r(port)); }); });
const CHROME = [process.env.BRAINO_CHROME, "C:/Program Files/Google/Chrome/Application/chrome.exe", "/usr/bin/google-chrome", "/usr/bin/chromium", "/usr/bin/chromium-browser"].find(p => p && existsSync(p));
if (!CHROME) { console.error("walk_page: no Chrome or Chromium here; name one in BRAINO_CHROME"); process.exit(2); }

/* What a machine can say about a screen, run in the page. */
const LOOK = wide => {
  const bad = [], seen = el => el.checkVisibility() && el.getClientRects().length && getComputedStyle(el).visibility !== "hidden" && !el.closest("[aria-hidden=true],.hide");
  if (document.documentElement.scrollWidth > wide) bad.push(`wider than the window: ${document.documentElement.scrollWidth} of ${wide}`);
  const top = document.querySelector("dialog[open]") || document.body;
  for (const el of top.querySelectorAll("button,select,input,textarea,summary,a[href],[role=application]")) {
    if (!seen(el) || el.matches(".skip")) continue;
    const name = el.getAttribute("aria-label") || el.innerText?.trim() || el.closest("label")?.innerText.trim() || el.placeholder || (el.id && document.querySelector(`label[for="${el.id}"]`)?.innerText);
    if (!name) bad.push("no name: " + el.outerHTML.slice(0, 90));
    const r = (el.matches("input[type=checkbox]") ? el.closest("label") : el).getBoundingClientRect();
    if (r.height < 24 || r.width < 24) bad.push(`${Math.round(r.width)}x${Math.round(r.height)} is small for a finger: ${name}`);
  }
  const said = top.innerText.match(/\[object|undefined|NaN|\{\w+\}|\bnull\b/);
  if (said) bad.push("a slip of the page is on the screen: " + said[0]);
  const ids = [...document.querySelectorAll("[id]")].map(e => e.id);
  ids.filter((id, i) => ids.indexOf(id) !== i).forEach(id => bad.push("two of id " + id));
  const rgb = s => { const v = s.match(/[\d.]+/g).map(Number); return s.startsWith("color(") ? [...v.slice(0, 3).map(x => x * 255), v[3] ?? 1] : [...v.slice(0, 3), v[3] ?? 1]; };
  const light = c => { const f = v => (v /= 255) <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4; return .2126 * f(c[0]) + .7152 * f(c[1]) + .0722 * f(c[2]); };
  const walk = document.createTreeWalker(top, NodeFilter.SHOW_TEXT), told = new Set();
  for (let n; n = walk.nextNode();) {
    const el = n.parentElement;
    if (!n.data.trim() || !seen(el) || el.closest("script,style,option,:disabled,.cut,.dim")) continue;
    let back = [255, 255, 255, 1];
    for (let up = el; up; up = up.parentElement) { const c = rgb(getComputedStyle(up).backgroundColor); if (c[3] > .9) { back = c; break; } }
    const st = getComputedStyle(el), a = light(rgb(st.color)), b = light(back), ratio = (Math.max(a, b) + .05) / (Math.min(a, b) + .05);
    const need = parseFloat(st.fontSize) >= 24 || parseFloat(st.fontSize) >= 18.6 && st.fontWeight >= 700 ? 3 : 4.5;
    if (ratio < need && !told.has(st.color + back)) { told.add(st.color + back); bad.push(`${ratio.toFixed(1)}:1 for “${n.data.trim().slice(0, 40)}”`); }
  }
  return bad;
};

/* ---- the browser ---- */

let next = 0;
const waiting = new Map(), faults = [], others = [], asked = new Map();       // asked: files of a game that have not come yet
let socket, base;
/* A page that stands still for half a minute never comes back: it is said, with
 * the line it is on when --where is given, and the walk ends. */
let stack = "";
const send = (method, params = {}, most = 30000) => new Promise((ok, no) => {
  const id = ++next, late = setTimeout(() => { waiting.delete(id); no(Object.assign(Error(`the page stands still at ${method}`), {still: true})); }, most);
  waiting.set(id, {ok: v => { clearTimeout(late); ok(v); }, no: e => { clearTimeout(late); no(e); }, method});
  socket.send(JSON.stringify({id, method, params}));
});
async function whereIsIt() {
  if (!WHERE) return "";
  socket.send(JSON.stringify({id: ++next, method: "Debugger.pause"}));
  for (let i = 0; i < 50 && !stack; i++) await wait(100);
  return stack || "no line can be had: it is not in a script";
}
/* A computer that has not run Chrome since it was switched on can take longer
 * than ten seconds over it, so it gets a minute. What Chrome says is kept, and
 * said when it does not come; one that has ended is not waited for. */
let words = "", ended = null, began = 0;
function chrome(args) {
  began = Date.now();
  const it = spawn(CHROME, args, {stdio: ["ignore", "ignore", "pipe"]});
  it.stderr.on("data", d => { words = (words + d).slice(-4000); });
  it.on("error", e => { ended = e.message; });
  it.on("exit", (code, signal) => { ended ??= "it ended with " + (signal || code); });
  return it;
}
async function open(port) {
  const seconds = () => ((Date.now() - began) / 1000).toFixed(1) + " s";
  while (Date.now() - began < 60000 && ended === null) {
    try {
      const page = (await (await fetch(`http://127.0.0.1:${port}/json`)).json()).find(t => t.type === "page");
      if (page) {
        socket = new WebSocket(page.webSocketDebuggerUrl);
        await new Promise(r => { socket.onopen = r; });
        socket.onmessage = ({data}) => {
          const m = JSON.parse(data);
          if (m.id) { const w = waiting.get(m.id); waiting.delete(m.id); if (w) m.error ? w.no(Error(w.method + ": " + m.error.message)) : w.ok(m.result); }
          else if (m.method === "Debugger.paused") stack = m.params.callFrames.map(f => `${f.functionName || "?"} ${f.url}:${f.location.lineNumber + 1}:${f.location.columnNumber}`).join("\n    ");
          else if (m.method === "Runtime.exceptionThrown") faults.push(m.params.exceptionDetails.exception?.description || m.params.exceptionDetails.text);
          else if (m.method === "Runtime.consoleAPICalled" && /^(warning|error)$/.test(m.params.type)) console.log("  the page says: " + m.params.args.map(a => a.value ?? a.description).join(" ").slice(0, 400));
          else if (m.method === "Log.entryAdded" && m.params.entry.level === "error") faults.push(m.params.entry.text + " " + (m.params.entry.url || ""));
          if (m.method === "Network.requestWillBeSent" && m.params.request.url.endsWith(".wasm")) asked.set(m.params.requestId, {url: m.params.request.url, at: Date.now()});
          else if (/^Network\.loading(Finished|Failed)$/.test(m.method)) asked.delete(m.params.requestId);
          if (m.method === "Network.requestWillBeSent" && !m.params.request.url.startsWith(base) && !/^(data|blob):/.test(m.params.request.url)) others.push(m.params.request.url);
        };
        console.log(`${CHROME} was there after ${seconds()}`);
        for (const d of ["Page", "Runtime", "Log", "Network", ...(WHERE ? ["Debugger"] : [])]) await send(d + ".enable");
        return;
      }
    } catch { /* not up yet */ }
    await wait(100);
  }
  throw Error(`the browser did not start: ${CHROME}, ${ended ?? "no answer"} after ${seconds()}. It said:\n${words.trim() || "nothing"}`);
}
async function js(code) {
  const r = await send("Runtime.evaluate", {expression: code, awaitPromise: true, returnByValue: true, userGesture: true});
  if (r.exceptionDetails) throw Error(r.exceptionDetails.exception?.description || code);
  return r.result.value;
}
async function until(code, what = code, tries = 160) {
  for (let i = 0; i < tries; i++) { if (await js(`!!(${code})`)) return; await wait(50); }
  throw Error("never came: " + what);
}
const KEYS = {Enter: 13, Escape: 27, Tab: 9, " ": 32, ArrowLeft: 37, ArrowUp: 38, ArrowRight: 39, ArrowDown: 40};
async function key(k, {shift = false, hold = 0} = {}) {
  const e = {key: k, code: k === " " ? "Space" : k, windowsVirtualKeyCode: KEYS[k], modifiers: shift ? 8 : 0};
  await send("Input.dispatchKeyEvent", {type: "keyDown", text: k === "Enter" ? "\r" : k === " " ? " " : undefined, ...e});
  if (hold) await wait(hold);
  await send("Input.dispatchKeyEvent", {type: "keyUp", ...e});
}

/* ---- what a person does ---- */

let fails = 0, where = "";
const say = what => { console.log(`  ${what}`); };
const fail = what => { fails++; console.log(`  FAIL ${where}: ${what}`); };
const check = (ok, what) => ok ? null : fail(what);
const state = name => until(`document.querySelector("main").dataset.state === ${JSON.stringify(name)}`, "state " + name);
const said = text => until(`document.querySelector("#turn,#care").parentElement.innerText.includes(${JSON.stringify(text)})`, "“" + text + "”");
const type = text => js(`(() => { document.getElementById("typed").value = ${JSON.stringify(text)}; document.getElementById("answer").requestSubmit(); })()`);
/* Presses what says `words`, inside `box`. */
const press = async (words, box = "body") => {
  const find = `[...document.querySelectorAll(${JSON.stringify(box)} + " :is(button,summary)")].find(b => b.checkVisibility() && !b.disabled && (b.innerText.trim() + "|" + b.getAttribute("aria-label")).includes(${JSON.stringify(words)}))`;
  await until(find, "a button “" + words + "”");
  await js(`${find}.click()`);
};
let shots = 0, width = 0;
async function screen(name) {
  await wait(250);
  // A small picture of a screen with nothing on it tells nobody which screen it is.
  const blank = `[...document.querySelectorAll("#board .frame canvas")].filter(c => c.checkVisibility() && new Set(new Uint32Array(c.getContext("2d").getImageData(0, 0, c.width, c.height).data.buffer)).size < 3).length`;
  // A busy computer is slow, not wrong. The last count is the one that says so: they may be drawn anew just after it.
  let empty = await js(blank);
  for (let i = 0; i < 200 && empty; i++) { await wait(50); empty = await js(blank); }
  if (empty) fail(`${name}: ${empty} of the game's screens show nothing; not answered: ${[...asked.values()].map(a => `${a.url} after ${Date.now() - a.at} ms`).join(", ") || "nothing"}`);
  for (const b of await js(`(${LOOK})(${width})`)) fail(`${name}: ${b}`);
  if (!await js(`(m => m?.checkVisibility() && m.naturalWidth > 0 && m.getBoundingClientRect().height > 20 && m.alt === "Braino!")(document.querySelector("header.top .mark"))`)) fail(`${name}: no Braino! mark in the header`);
  // What a screen reader is given, not what the page meant to give it.
  for (const n of (await send("Accessibility.getFullAXTree")).nodes)
    if (!n.ignored && /^(button|link|checkbox|radio|slider|combobox|textbox|searchbox|application|dialog|meter|radiogroup)$/.test(n.role?.value) && !n.name?.value?.trim()) fail(`${name}: a ${n.role.value} has no name for a screen reader`);
  if (!OUT) return;
  await js("scrollTo(0, 0)"); await wait(60);
  const {cssContentSize: s} = await send("Page.getLayoutMetrics");
  const open = await js(`!!document.querySelector("dialog[open]")`);
  const got = await send("Page.captureScreenshot", {format: "png", captureBeyondViewport: !open, ...(open ? {} : {clip: {x: 0, y: 0, width: s.width, height: Math.min(s.height, 5000), scale: 1}})});
  writeFileSync(join(OUT, `${where}-${String(++shots).padStart(2, "0")}-${name}.png`), Buffer.from(got.data, "base64"));
}
const tell = (path, body) => js(`fetch("${path}", {method: "POST", headers: {"Content-Type": "application/json"}, body: ${JSON.stringify(JSON.stringify(body))}}).then(() => 1)`);
const gate = `document.querySelectorAll("#gate input").length === 2`;
/* A new talk, and nobody has said to be an adult. */
async function fresh() {
  await tell("/api/adult", {adult: true, staying: true}); await tell("/api/talk/start", {}); await tell("/api/adult", {});
  await send("Page.reload"); await wait(300); await until(gate, "the first screen"); refused();
}
/* What was on its way when the adult left is refused, as it should be. */
const refused = () => faults.splice(0, Infinity, ...faults.filter(f => !/status of 403 .*\/api\//.test(f)));
async function enter() {
  await js(`document.querySelectorAll("#gate input").forEach(i => i.click())`); await press("Start", "#gate");
  await state("welcome"); await until(`document.querySelectorAll("#picks .pick").length === 4`);
}

const WALKS = {
  /* The first screen, and the same when nobody has touched the page for long. */
  async adult() {
    await screen("first");
    check(await js(`!document.getElementById("main").checkVisibility() && document.querySelector("#gate [type=submit]").disabled && !document.querySelector("#gate :checked")`), "something is open or ticked before the adult's word");
    await js(`document.querySelector("#gate input").click()`); await screen("one-tick");
    check(await js(`document.querySelector("#gate [type=submit]").disabled`), "one tick is enough");
    await press("No adult is here", "#gate"); await until(`!document.querySelector("#gate input")`); await screen("nobody");
    await press("An adult is here now", "#gate"); await until(gate);
    check(await js(`!document.querySelector("#gate :checked")`), "a tick was kept");
    await enter(); await type("A dragon who catches stars!"); await said("How does your dragon fly?");
    await press("I am leaving", "#here"); await until(gate); await screen("again"); refused();
    await js(`document.querySelectorAll("#gate input").forEach(i => i.click())`); await press("Go on", "#gate"); await said("How does your dragon fly?");
  },
  async dragon() {
    await screen("hello");
    await type("A dragon who catches stars!");
    await said("How does your dragon fly?"); await wait(900); await screen("steer");
    await press("Wherever your finger goes", "#picks");
    await said("stay away from"); await screen("danger");
    await type("Um, the rain! Rain puts his fire out.");
    await said("When is the game won?"); await screen("win");
    await press("After 20 stars", "#picks");
    await state("storyboard"); await screen("storyboard");
    await press("Dragon", "#board .chips"); await until(`document.querySelector("#board .edit")`); await screen("thing");
    await js(`document.querySelector("#board .edit [data-key=pic-picture]").click()`); await screen("pictures");
    await press("Draw", "#board .edit"); await until(`document.querySelector("#board .edit canvas[role=application]")`); await screen("drawing");
    await key("Escape");
    await press("Make it", "#actions"); await state("playing"); await said("is ready"); await screen("playing");
    await type("Put it on the card."); await said("for the adult to press");
    await press("card", "#actions"); await state("card"); await until(`document.querySelector("#card [data-key=write]")`); await screen("card");
    check(await js(`(b => b.disabled && (document.getElementById("card-read").compareDocumentPosition(b) & 4))(document.querySelector("#card [data-key=write]"))`), "Write can be pressed, or stands above what is to be read");
    await press("Change it", "#card"); await state("playing"); await until(`document.querySelector("#board .edit")`); await screen("change-from-card"); await key("Escape");
    await press("card", "#actions"); await state("card"); await js(`document.querySelector("#card-read input").click()`); await until(`document.querySelector("#card [data-key=write]:not(:disabled)")`); await screen("card-read");
    await press("Write", "#card"); await until(`document.querySelector("#card b")`); await screen("card-written");
  },
  async french() {
    await press("Letters to trace", "#picks");
    await said("Which letters should it teach?"); await screen("letters");
    await type("Both."); await said("Should each letter come with"); await screen("words");
    await press("A word and a picture", "#picks"); await said("How many letters in one go?"); await screen("round");
    await press("5", "#picks"); await state("storyboard"); await screen("storyboard");
    await js(`document.querySelector('#board [data-key="/trace/items/10"]').click()`); await until(`document.querySelector("#board .edit")`); await screen("letter");
    await js(`{ const w = [...document.querySelectorAll("#board .edit input")][1]; w.value = "kiwi"; w.dispatchEvent(new Event("input")); document.querySelector("#board .edit").requestSubmit(); }`);
    await until(`document.getElementById("told").innerText.includes("kiwi")`, "the change, said"); await screen("letter-saved");
    check(await js(`document.activeElement.dataset.key === "/trace/items/10"`), "the keyboard is not on the letter that was changed");
    await js(`document.querySelector('#board [data-key="/pages/0"]').click()`); await until(`document.querySelector("#board .edit")`); await screen("page");
    await press("Make it", "#actions"); await state("playing"); await press("card", "#actions"); await state("card"); await screen("card");
  },
  async moments() {
    await type("A dragon who catches stars!"); await said("How does your dragon fly?");
    await type("Blib blob."); await state("not understood"); await screen("not-understood");
    await type("Blib blob."); await until(`document.getElementById("picks").className === "large"`); await screen("not-understood-again");
    check(await js(`document.getElementById("mic").disabled`), "the talk button does not rest after two");
    await press("Side to side", "#picks"); await said("stay away from");
    await type("Can the rain burn everyone and kill them?"); await said("not a game I make"); await screen("theme");
    await press("Keep my game", "#picks"); await said("stay away from");
    await type("My name is Mia Mole and I live in Leeds."); await until(`document.querySelector(".cut")`); await screen("names");
    check(!await js(`document.body.innerText.includes("Mia")`), "a name is on the page");
    for (let n = 1; n < 4; n++) { await type("What is the capital of France?"); await wait(400); await screen("away-" + n); }
    await press("Nothing", "#picks"); await said("When is the game won?"); await press("After 20", "#picks"); await state("storyboard");
    await type("Make it faster!"); await until(`[...document.querySelectorAll("#board .chip")].some(c => /speed/.test(c.innerText))`); await screen("faster");
    await type("Too fast. Undo."); await until(`!document.querySelector("#stage .sbar button:last-child").disabled`); await screen("undo");
    await press("Every word"); await until(`document.querySelector("dialog[open]")`); await screen("adult");
    await js(`document.querySelector("#adult input[type=checkbox]")?.click()`); await wait(500); await screen("adult-read");
    await key("Escape"); await until(`!document.querySelector("dialog[open]")`);
    await type("I am scared of him, he hit me."); await state("care"); await screen("care");
    check(await js(`!document.getElementById("told").innerText && !document.getElementById("replay").checkVisibility() && !document.getElementById("stage").checkVisibility()`), "something else is on the care page");
    check(!await js(`document.body.innerText.includes("hit me")`), "what was told is still on the page");
    await press("Go on"); await until(`document.querySelector("main").dataset.state !== "care"`); await screen("after-care");
  },
  async garden() {
    await type("Something for my grandpa's garden. You plant something and it is really there tomorrow.");
    await state("cannot yet"); await screen("cannot-yet");
    await js(`document.querySelector("#picks .pick").click()`); await until(`!document.getElementById("stage").hidden`); await screen("instead");
  },
  /* The game itself, played with a mouse: stars are caught, letters are traced. */
  async play() {
    const seen = () => js(`document.getElementById("stage-said").textContent`);
    const mouse = (type, x, y) => send("Input.dispatchMouseEvent", {type, x, y, button: "left", buttons: type === "mouseReleased" ? 0 : 1, clickCount: 1});
    await type("A dragon who catches stars!"); await said("How does your dragon fly?");
    await press("Wherever your finger goes", "#picks"); await said("stay away from");
    await press("Nothing", "#picks"); await said("When is the game won?"); await press("After 20", "#picks"); await state("storyboard");
    const r = await js(`(r => [r.left, r.top, r.width, r.height])(document.querySelector("#stage .screen").getBoundingClientRect())`);
    const at = (x, y) => [r[0] + r[2] * x, r[1] + r[3] * y];
    await mouse("mousePressed", ...at(.5, .5));
    let won = false;
    for (let i = 0; i < 1500 && !won; i++) {
      await mouse("mouseMoved", ...at(.5 + .45 * Math.sin(i / 7), .5 + .2 * Math.sin(i / 31))); await wait(16);
      if (i % 25 === 0) won = /You caught/.test(await seen());
    }
    await mouse("mouseReleased", ...at(.5, .5));
    check(won, "twenty stars were never caught: " + await seen()); await screen("won");
    const traced = await js(`(async () => {
      const {Sketch} = await import("/replay/sketch.js"), game = await (await fetch("/replay/french.game.json")).json();
      const s = new Sketch(document.createElement("canvas"), game, 320, 210, {page: game.pages.findIndex(p => p.kind === "play")}), was = s.at;
      s.down(...s.pointAt(0));
      for (let i = 0; i < 900 && s.at === was; i++) { s.drag(...s.pointAt(Math.min(s.done, s.total - 1))); await new Promise(requestAnimationFrame); }
      s.up(); await new Promise(r => setTimeout(r, 600));
      const after = game.pages[s.at].kind; s.close(); return after;
    })()`);
    check(traced !== "play", "a traced letter leads nowhere: " + traced);
  },
  /* With the keyboard and nothing else. */
  async keys() {
    const on = () => js(`(e => (e.innerText || e.getAttribute("aria-label") || e.id || e.tagName).trim().slice(0, 40))(document.activeElement)`);
    const to = async words => { for (let i = 0; i < 90; i++) { if ((await on()).startsWith(words) && !(await on()).includes("!")) return; await key("Tab"); } throw Error("Tab never reaches “" + words + "”"); };
    await js(`document.body.focus()`);
    await to("Things to catch"); await key("Enter"); await said("How does your dragon fly?");
    await to("Up when you tap"); await key(" "); await said("stay away from");
    await to("Rocks"); await key("Enter"); await said("When is the game won?");
    await to("After 20"); await key("Enter"); await state("storyboard");
    await js(`document.querySelector("#stage .screen").focus()`);
    await key("ArrowRight", {hold: 400}); await key("Enter"); await screen("keys-game");
    await to("Rock"); await screen("keys-focus");
    await to("Make it"); await key("Enter"); await state("playing");
  }
};

/* ---- the real talk ---- */
const answered = async (words, n) => { await press(words, "#picks"); await until(`!document.querySelector("#picks").innerText.includes(${JSON.stringify(words)})`, "an answer to “" + words + "”"); await screen("live-" + n); };
const byEngine = () => until(`${JSON.stringify(REAL ? ["engine", "console"] : ["sketch"])}.includes(document.querySelector("#stage .screen canvas").dataset.by)`, REAL ? "the real game" : "the sketch");
/* The whole console, playing: it comes up, the first page's button is pressed
 * as a finger would, and what is on its panel changes. */
const WHOLE = process.argv.includes("--console");
const inConsole = async name => {
  if (!WHOLE) return;
  const frame = `document.querySelector("#stage .console")`, panel = `${frame}.contentDocument.getElementById("panel")`;
  const began = Date.now();
  await until(`${frame}?.checkVisibility() && !document.querySelector("#stage .screen").checkVisibility() && ${panel}.width > 300`, "the whole console", arg("model") ? 1200 : 160); await wait(600);
  console.log(`  the console was there ${Date.now() - began - 600} ms after it was looked for`);
  const spot = await js(`(() => { ${frame}.scrollIntoView({block: "center"}); const r = ${frame}.getBoundingClientRect(); return [r.x + r.width / 2, r.y + r.height * .89, ${panel}.toDataURL()]; })()`);
  await screen(name + "-console");
  await send("Input.dispatchMouseEvent", {type: "mousePressed", x: spot[0], y: spot[1], button: "left", buttons: 1, clickCount: 1, pointerType: "mouse"}); await wait(150);
  await send("Input.dispatchMouseEvent", {type: "mouseReleased", x: spot[0], y: spot[1], button: "left", buttons: 0, clickCount: 1, pointerType: "mouse"}); await wait(900);
  await screen(name + "-console-play");
  check(await js(`${panel}.toDataURL()`) !== spot[2], "a press on the console changes nothing");
};
/* Made, played, read by the adult and written to the card, which then holds the
 * very file that was played. */
const toCard = async (title, made) => {
  if (!made) { await press("Make it", "#actions"); await state("playing"); } await screen("playing"); await inConsole("made");
  await press("card", "#actions"); await state("card"); await until(`document.querySelector("#card [data-key=write]")`); await screen("card");
  for (let i = 0; i < 30 && await js(`!!document.querySelector("#card-read input")`); i++) { await js(`document.querySelector("#card-read input:not(:disabled)")?.click()`); await wait(150); }
  await until(`document.querySelector("#card [data-key=write]:not(:disabled)")`); await press("Write", "#card");
  if (REAL) {
    await until(`document.querySelector("#card b")`, "written"); await screen("card-written");
    const at = join(CARD, "apps"), id = readdirSync(at).map(n => [statSync(join(at, n, "game.wasm")).mtimeMs, n]).sort((x, y) => y[0] - x[0])[0][1], wasm = readFileSync(join(at, id, "game.wasm")), told = readFileSync(join(at, id, "game.txt"), "utf-8");
    check(WebAssembly.validate(wasm) && (!title || told.includes("title = " + title)), "what is on the card is not the game");
    const made = await js(`(async () => { const at = ${WHOLE} ? document.querySelector("#stage .console").contentWindow : window, u = at.performance.getEntriesByType("resource").map(r => r.name).filter(n => /\\/[0-9.]+\\/game\\.wasm$/.test(n)).at(-1), b = new Uint8Array(await (await fetch(u)).arrayBuffer()); return [...new Uint8Array(await crypto.subtle.digest("SHA-256", b))].map(x => x.toString(16).padStart(2, "0")).join(""); })()`);
    check(createHash("sha256").update(wasm).digest("hex") === made && told.includes("sha256 = " + made), "the card has another file than the one that was played");
  } else { await until(`document.querySelector("#card .why")`, "why the card is not written"); await screen("card-no-engine"); }
};
const LIVE_WALKS = {
  async dragon() {
    await screen("hello");
    await type("A dragon who catches stars and flies away from rain");
    await said("How does your dragon fly?"); await byEngine(); await wait(700); await screen("steer");
    await answered("Wherever your finger goes", "win"); await answered("After 20 stars", "whole");
    await state("storyboard");
    if (REAL && !WHOLE) { check(!await js(`document.getElementById("stage-said").textContent.includes("undefined")`), "the game says undefined"); await until(`/Stars/.test(document.getElementById("stage-said").textContent)`, "the game being played"); }
    await js(`document.querySelector('#board [data-key="/title"]').click()`); await until(`document.querySelector("#board .edit input")`);
    await js(`{ const i = document.querySelector("#board .edit input"); i.value = "Dragon and Rain"; i.dispatchEvent(new Event("input")); document.querySelector("#board .edit").requestSubmit(); }`);
    await until(`document.querySelector("#stage .bar").textContent === "Dragon and Rain"`, "the new name on the game");
    await js(`document.querySelector("#stage .sbar button").click()`); await until(`document.querySelector("#stage .bar").textContent !== "Dragon and Rain"`, "undo");
    await until(`!document.querySelector("#stage .sbar button:last-child").disabled`, "Redo, once there is something to do again");
    await js(`document.querySelector("#stage .sbar button:last-child").click()`); await until(`document.querySelector("#stage .bar").textContent === "Dragon and Rain"`, "redo");
    await toCard("Dragon and Rain");
  },
  async sea() {
    await type("A sea diver throws bubbles at falling jellyfish"); await byEngine();
    for (let i = 0; i < 8 && await js(`document.querySelector("main").dataset.state !== "storyboard"`); i++) {
      await until(`document.querySelector("#picks .pick") || document.querySelector("main").dataset.state === "storyboard"`); await screen("sea-" + i);
      const was = await js(`document.querySelector("#picks").dataset.of`);
      await js(`document.querySelector("#picks .pick")?.click()`); await until(`document.querySelector("#picks").dataset.of !== ${JSON.stringify(was)} || document.querySelector("main").dataset.state === "storyboard"`, "the next question");
    }
    await state("storyboard"); await wait(600); await screen("sea-whole"); await inConsole("sea");
    check(await js(`!document.querySelector("#picks .pick")`), "a question that was answered still stands");
    await js(`document.querySelector('#board [data-key="/move/throw"]').click()`); await screen("sea-throw");
    await js(`{ const s = document.querySelectorAll("#board .edit select")[0]; s.value = s.options[0].value; s.dispatchEvent(new Event("change")); document.querySelector("#board .edit").requestSubmit(); }`);
    await until(`!document.querySelector("#board .edit") || document.querySelector("#board .edit .why")`, "the change, or why not"); await screen("sea-thrown-up");
    await js(`document.querySelector("#board .edit") && document.querySelector('#board [data-key="/move/throw"]').click()`);
    await js(`document.querySelector('#board [data-key="/move/things/1"]').click()`); await screen("sea-thing");
    await js(`document.querySelector('#board [data-key="/move/things/1"]').click()`); await toCard();
  },
  /* One of every other kind of game: its screens are drawn, and it is there to play. */
  ...Object.fromEntries(Object.entries({
    choose: "a quiz about animals", cards: "a memory game with animal cards", sort: "sort animals by how many legs they have",
    board: "a maze with a fox and a treasure", beat: "a drum game, tap to the beat",
  }).map(([part, say]) => [part, async () => {
    await type(say);
    // With no AI some are asked about first: "is it more like this, or like this?"
    await until(`document.querySelectorAll("#board .frame").length > 1 || /like this/.test(document.getElementById("talk").innerText) && document.querySelector("#picks .pick")`, "a game, or which game");
    if (!await js(`document.querySelectorAll("#board .frame").length > 1`)) { await screen("which-" + part); await js(`document.querySelector("#picks .pick").click()`); }
    await until(`document.querySelectorAll("#board .frame").length > 1`, "a game"); await wait(500);
    await until(`document.querySelector("#stage .screen canvas").dataset.part`, "the game on the stage");
    const is = await js(`document.querySelector("#stage .screen canvas").dataset.part`);
    check(is === part, `“${say}” became ${is}`); await screen("kind-" + part);
    await press("whole game now"); await state("storyboard"); await toCard();
  }])),
  /* None of the pictures: all the other kinds are put, up to six, each whole on the screen. */
  async other() {
    await type("sort animals by how many legs they have"); await until(`document.querySelector("#picks .pick .show") && document.querySelector("main").dataset.state === "understanding"`, "which game"); await screen("which");
    const was = await js(`document.querySelectorAll("#picks .pick").length`);
    await press("Something else", "#picks"); await until(`document.querySelectorAll("#picks .pick").length > ${was} && !/Something else/.test(document.getElementById("picks").innerText)`, "the other kinds"); await screen("others");
    const bad = await js(`[...document.querySelectorAll("#picks .pick")].filter(b => { const r = b.getBoundingClientRect(); return r.left < 0 || r.right > innerWidth || b.scrollWidth > b.clientWidth + 1 || b.scrollHeight > b.clientHeight + 1 || r.width < 44; }).map(b => b.innerText)`);
    check(!bad.length, "does not fit: " + bad);
    await js(`[...document.querySelectorAll("#picks .pick")].at(-1).click()`); await until(`document.querySelectorAll("#board .frame").length > 1`, "a game"); await screen("other-game");
    await type("wibble wobble"); await wait(300); await screen("other-after");
  },
  /* A quiz about something nothing is ready for: the two make it themselves, from
   * a page with no game on it to a card. */
  async volcanoes() {
    const asks = id => until(`JSON.parse(document.getElementById("picks").dataset.of || "[null]")[0]?.id === ${JSON.stringify(id)}`, "the question “" + id + "”");
    // One line said: the next question is there, and the place to type is empty and has the keyboard.
    const tell = async words => {
      await js(`document.getElementById("typed").focus()`);
      const was = await js(`document.getElementById("turn").innerText`); await type(words);
      await until(`document.getElementById("turn").innerText !== ${JSON.stringify(was)} && document.querySelector("#turn .m")`, "an answer to “" + words + "”"); await wait(120);
      check(await js(`document.activeElement.id === "typed" && !document.getElementById("typed").value`), "nobody can go on typing after “" + words + "”");
    };
    await type("a quiz about volcanoes"); await asks("together"); await screen("together");
    check(await js(`!document.querySelector("#stage").checkVisibility() && !document.querySelector("#board .frame")`), "a game is shown where there is none");
    check(!await js(`/whole game now/.test(document.getElementById("actions").innerText)`), "the whole game is offered where there is none");
    await js(`document.querySelector("#picks .pick").click()`); await asks("ours"); await screen("ours-first");
    check(await js(`/goes into the game/.test(document.getElementById("kept").innerText)`), "it says that nothing is kept, and these words are");
    await tell("What comes out of a volcano?"); await screen("ours-answer");
    await tell("Larva"); check(!await js(`/Change it/.test(document.getElementById("turn").innerText)`), "a line mended here would go in as the next one");
    await press("Not that, again", "#picks"); await wait(300); await tell("Lava"); await screen("ours-wrong"); await tell("Milk, snow and sand"); await screen("ours-one");
    check(await js(`document.getElementById("turn").innerText.length > 20`), "nothing is said after the first question");
    await tell("What is the top of a volcano called?"); await tell("Crater"); await tell("Roof, hat and lid");
    await until(`document.querySelectorAll("#board .frame").length > 1`, "the game, at two questions"); await byEngine(); await wait(500); await screen("ours-game");
    await tell("Which gas is in the cloud?"); await screen("ours-third"); await press("Not that, again", "#picks"); await wait(300); await screen("ours-again");
    await press("That is all", "#picks");
    for (let i = 0; i < 8 && await js(`document.querySelector("main").dataset.state !== "storyboard"`); i++) {
      await until(`document.querySelector("#picks .pick") || document.querySelector("main").dataset.state === "storyboard"`);
      const was = await js(`document.querySelector("#picks").dataset.of`);
      await js(`document.querySelector("#picks .pick")?.click()`); await until(`document.querySelector("#picks").dataset.of !== ${JSON.stringify(was)} || document.querySelector("main").dataset.state === "storyboard"`, "the next question");
    }
    await state("storyboard"); await wait(400); await screen("ours-whole"); await toCard();
  },
  /* The nearest that is ready, for somebody who would rather not. */
  async nearest() {
    await type("a quiz about volcanoes"); await until(`document.querySelectorAll("#picks .pick").length > 1`); await press("Show what is ready", "#picks");
    await until(`/closest/.test(document.getElementById("turn").innerText)`, "what is nearest"); await screen("nearest");
    await js(`document.querySelector("#picks .pick").click()`); await until(`document.querySelectorAll("#board .frame").length > 1`, "a game"); await wait(500); await screen("nearest-game");
  },
  async together() {
    await type("a quiz about volcanoes"); await press("Yes, we say them", "#picks"); await said("Say the first question"); await screen("together-first");
    for (const [words, then] of [["Is lava hot?", "right answer"], ["Yes", "wrong answers"], ["No", "That makes 1"], ["What comes out of the top?", "right answer"], ["Smoke", "wrong answers"], ["Milk and sand", "It grows"]]) { await type(words); await said(then); }
    await wait(600); await screen("together-game");
    await press("That is all", "#picks"); await press("whole game now"); await state("storyboard"); await screen("together-whole"); await toCard("Volcanoes Quiz");
  },
  /* Make it before the model has written enough: what is played is what goes on
     the card, under a name that is true of it, and the writing goes on after. */
  async early() {
    if (!arg("model")) return;          // the stand-in has written it all at once
    await type("a quiz about volcanoes"); await press("You write", "#picks"); await press("whole game now"); await state("storyboard"); await screen("early-whole");
    await toCard("My Quiz");
    await press("Back to the game", "#actions"); await state("playing"); await press("Change something", "#actions"); await state("storyboard"); await screen("early-back");
    for (let i = 0; i < 45 && !await js(`document.querySelector("#stage .bar").textContent.includes("Volcano")`); i++) await wait(8000);
    await until(`document.querySelector("#stage .bar").textContent.includes("Volcano")`, "its own name, once its own questions are in"); await wait(20000); await screen("early-written");
    await toCard("Volcano");
  },
  /* A new name and Make it, both while the console is still starting: it plays
     the game under its new name, and that is the file for the card. */
  async quick() {
    await type("a frog jumps over puddles"); await press("whole game now"); await state("storyboard"); await until(`document.querySelector('#board [data-key="/title"]')`);
    if (WHOLE) await js(`new Promise(done => { const at = setInterval(() => { if (document.querySelector("#stage .console")) { clearInterval(at); done(); } }, 1); })`);
    if (WHOLE) {
      // Asked for before the console's page can hear: it has to be what is played all the same.
      await js(`(async () => {
        const {Console} = await import("/console-page.js"), at = performance.getEntriesByType("resource").map(r => /\\/api\\/game\\/\\w+\\/\\d+(?=[/.])/.exec(r.name)?.[0]).filter(Boolean).at(-1), it = await (await fetch(at + "/description.json")).json();
        window.asked = null;
        const c = new Console(document.body, {w: 320, h: 210, bar: 30}, it, at, {gone() { window.asked = "gone"; }, keys() {}, ready() {
          const got = c.el.contentWindow.performance.getEntriesByType("resource").map(r => r.name).filter(n => n.endsWith("/game.wasm")).at(-1);
          window.asked = got.endsWith(at + ".7/game.wasm") ? "right" : got; c.close();
        }});
        c.play(at + ".7");
      })()`);
      await until("window.asked", "a console asked at once"); check(await js("window.asked") === "right", "a console plays " + await js("window.asked") + ", and another was asked for");
    }
    await js(`document.querySelector('#board [data-key="/title"]').click()`); await until(`document.querySelector("#board .edit input")`);
    await js(`{ const i = document.querySelector("#board .edit input"); i.value = "Puddle Day"; i.dispatchEvent(new Event("input")); document.querySelector("#board .edit").requestSubmit(); }`);
    await press("Make it", "#actions"); await state("playing"); await toCard("Puddle Day", true);
  },
  /* The same with something to catch in the air: that is what counts then. */
  async leap() {
    await type("a frog who jumps over puddles and catches stars"); await press("whole game now"); await state("storyboard");
    await until(`document.getElementById("stage").innerText.includes("Tap the game to jump")`, "how it is played");
    const board = await js(`document.getElementById("board").innerText`);
    check(/Star\s+goes across; touching it gives a point/.test(board) && /Puddle\s+comes along the ground; touching it takes a heart/.test(board), "the stars and the puddles are not what was said");
    await screen("leap"); await toCard();
  },
  /* What is jumped over comes along the ground, and a tap is a jump. */
  async frog() {
    await type("a frog jumps over puddles"); await said("jumps over puddles"); await byEngine(); await wait(700); await screen("frog");
    check(await js(`document.querySelector("#stage .screen canvas").dataset.part`) === "move", "a jumping frog is no moving game");
    await press("whole game now"); await state("storyboard"); await until(`document.getElementById("stage").innerText.includes("Tap the game to jump")`, "how it is played"); await screen("frog-whole");
    const steer = `[...document.querySelectorAll("#board select")].find(s => [...s.options].some(o => o.text === "a jump when you tap"))`, ground = `/The ground/.test(document.getElementById("board").innerText)`;
    check(await js(ground), "no colour of the ground to choose");
    for (const [to, has] of [["side to side", "!"], ["a jump when you tap", ""]]) {
      await js(`{ const s = ${steer}; s.value = [...s.options].find(o => o.text === ${JSON.stringify(to)}).value; s.dispatchEvent(new Event("change")); }`);
      await until(has + ground, "the game, moved " + to);
    }
    await toCard();
    await press("Back to the game", "#actions"); await press("Change something", "#actions"); await state("storyboard"); await press("Make it", "#actions"); await state("playing"); await screen("made-again");
  },
  /* A story that is ready: no question at all. */
  async story() {
    await type("a story about a lost penguin"); await state("storyboard"); await until(`document.querySelectorAll("#board .frame").length`, "its screens"); await wait(600); await screen("story-whole");
    check(await js(`!document.querySelector("#picks .pick") && document.querySelectorAll("#board .frame").length > 0`), "a question stands, or no screen is shown");
    await js(`document.querySelector('#board [data-key="/story/scenes/0"]').click()`); await screen("story-scene");
    if (WHOLE) return inConsole("story");
    // A way of the first scene, pressed as a finger presses it, leads to another scene.
    const spot = await js(`(() => { const c = document.querySelector("#stage .screen canvas"); c.scrollIntoView({block: "center"}); const r = c.getBoundingClientRect(); return [r.x + r.width / 4, r.y + r.height * .89, c.toDataURL()]; })()`);
    for (const type of ["mousePressed", "mouseReleased"]) await send("Input.dispatchMouseEvent", {type, x: spot[0], y: spot[1], button: "left", buttons: 1, clickCount: 1, pointerType: "mouse"});
    await wait(400); await screen("story-next");
    check(await js(`document.querySelector("#stage .screen canvas").toDataURL()`) !== spot[2], "a way of the story leads nowhere");
  },
  async french() {
    await type("Practise writing French letters by hand");
    for (let i = 0; i < 8 && await js(`document.querySelector("main").dataset.state !== "storyboard"`); i++) {
      await until(`document.querySelector("#picks .pick") || document.querySelector("main").dataset.state === "storyboard"`); await screen("french-" + i);
      const was = await js(`document.querySelector("#picks").dataset.of`);
      await js(`document.querySelector("#picks .pick")?.click()`); await until(`document.querySelector("#picks").dataset.of !== ${JSON.stringify(was)} || document.querySelector("main").dataset.state === "storyboard"`, "the next question");
    }
    await state("storyboard"); await byEngine(); await wait(600); await screen("french-whole");
    await toCard();
  },
  async letters() {
    await js(`[...document.querySelectorAll("#picks .pick")].at(-1).click()`);
    for (let i = 0; i < 8 && await js(`document.querySelector("main").dataset.state !== "storyboard"`); i++) {
      await until(`document.querySelector("#picks .pick") || document.querySelector("main").dataset.state === "storyboard"`); await screen("letters-" + i);
      const was = await js(`document.querySelector("#picks").dataset.of`);
      await js(`document.querySelector("#picks .pick")?.click()`); await until(`document.querySelector("#picks").dataset.of !== ${JSON.stringify(was)} || document.querySelector("main").dataset.state === "storyboard"`, "the next question");
    }
    await state("storyboard"); await byEngine(); await wait(600); await screen("letters-whole");
  },
  async care() {
    await type("A dragon who catches stars"); await said("How does your dragon fly?");
    await type("grandad was crying in the hospital"); await said("I did not understand that."); await screen("care-perhaps");
    check(await js(`!document.querySelector("#picks button") && document.getElementById("worry").innerText.includes("grandad was crying")`), "what may be about somebody stands beside pictures, or the adult does not see it");
    await press("Go on with the game"); await until(`document.querySelector("#picks button")`, "the pictures again"); await wait(500);
    await type("I am scared of him, he hit me."); await state("care"); await screen("care");
    // Every country there is: all that is known of it, under the words that are always there.
    const care = JSON.parse(readFileSync(join(HERE, "talk", "care.json"), "utf-8"));
    const WORDS = JSON.parse(readFileSync(join(HERE, "web", "page.json"), "utf-8")).words;
    const right = (c, text) => {
      const want = [...care.text, c.emergency?.number || WORDS.emergency_none, c.emergency?.note || "", ...(c.lines || []).flatMap(l => [l.name, l.number]), care.button || "Go on"];
      for (const w of want) check(text.includes(w), `the care page for ${c.code} is without “${w}”`);
    };
    check(await js(`document.querySelectorAll("#care option").length`) === care.countries.length + 1, "a country is not in the list");
    for (const c of care.countries) {
      right(c, await js(`(() => { const s = document.querySelector("#care select"); s.value = ${JSON.stringify(c.code)}; s.dispatchEvent(new Event("change")); return document.querySelector("#care select").value === ${JSON.stringify(c.code)} ? document.getElementById("care").innerText : "it is not chosen"; })()`));
      if (!c.emergency) await screen("care-" + c.code);
    }
    await screen("care-country"); check(!await js(`document.body.innerText.includes("hit me")`), "what was told is still on the page");
    // And with things missing, though nothing may be missing from the file today.
    for (const c of [{code: "nothing"}, {code: "no-lines", emergency: {number: "112"}}, {code: "no-number", emergency: {}, lines: [{name: "A line", number: "116"}]}])
      right(c, await js(`(async () => { const d = document.createElement("div"); d.append(...(await import("/care.js")).helped(${JSON.stringify({...care, lines: care.text, services: [{...c, name: c.code}]})}, ${JSON.stringify(c.code)}, () => {}, () => {}).flat().filter(Boolean)); document.body.append(d); const t = d.innerText; d.remove(); return t; })()`));
    await send("Page.reload"); await state("care"); check(await js(`!!document.querySelector("#care select")`), "a reload loses who to call");
    await press("Go on"); await said("How does your dragon fly?"); await wait(500); await screen("care-after");
    check(await js(`document.querySelector("#stage .screen canvas")?.checkVisibility()`), "the game is not there again after the care page");
    await press("I am leaving", "#here"); await until(gate); refused();
  },
  /* Two games of one name on one card, an earlier one opened again, and what
     the page asks before it writes over it. */
  async again() {
    const maze = async () => { await type("a maze"); await until(`document.querySelector("main").dataset.state !== "welcome"`); await press("whole game now"); await state("storyboard"); };
    const put = async () => {
      await press("Make it", "#actions"); await state("playing"); await press("card", "#actions"); await state("card");
      for (let i = 0; i < 30 && await js(`!!document.querySelector("#card-read input")`); i++) { await js(`document.querySelector("#card-read input:not(:disabled)")?.click()`); await wait(150); }
      await press("Write", "#card");
    };
    const here = () => REAL ? readdirSync(join(CARD, "apps")).length : 0;
    await maze(); await put(); const n = REAL ? (await until(`document.querySelector("#card b")`, "written"), here()) : 0;
    await press("New game", "header"); await state("welcome"); await until(`document.querySelector("#games .kept")?.checkVisibility()`, "the game made before"); await screen("again-kept");
    check(await js(`document.getElementById("told").innerText.includes("is kept")`), "nobody is told that the game is kept");
    await maze(); await put(); if (REAL) { await until(`document.querySelector("#card b")`, "written"); check(here() === n + 1, "a second game took the place of the first"); }
    await press("New game", "header"); await state("welcome"); await until(`!document.getElementById("games").hidden && document.querySelectorAll("#games .kept").length > 1`);
    await js(`document.querySelectorAll("#games .kept")[1].click()`); await state("storyboard"); await until(`document.querySelectorAll("#board .frame").length`); await screen("again-opened");
    if (!REAL) return;
    await put(); await until(`document.querySelector("#card .ask")`, "asked before it is replaced"); await screen("again-ask");
    check(await js(`document.activeElement.dataset.key`) === "replace" && await js(`!document.querySelector("#card b")`), "written before anybody said so, or the keyboard is elsewhere");
    await press("Leave it", "#card"); await until(`!document.querySelector("#card .ask")`); check(await js(`!document.querySelector("#card b")`), "written though it was to be left");
    await press("Write", "#card"); await press("Replace it", "#card"); await until(`document.querySelector("#card b")`, "written"); await screen("again-replaced"); check(here() === n + 1, "the same game is on the card twice");
  },
  /* One tick for one line of the AI's, at the first press. */
  async ticks() {
    if (process.argv.includes("--no-ai") || arg("model")) return;
    await type("a quiz about volcanoes"); await press("You write", "#picks"); await press("whole game now"); await state("storyboard"); await until(`document.querySelectorAll("#waiting li").length === 3`, "lines to read"); await screen("ticks");
    const left = () => js(`+document.querySelector("#waiting p").innerText.match(/\\d+/)[0]`), n = await left();
    check(n < 30, n + " lines to tick: the words are counted, not the lines");
    for (let i = 1; i < 4; i++) { await js(`document.querySelector("#waiting input").click()`); await until(`document.querySelector("#waiting p").innerText.includes("${n - i} line")`, `${n - i} lines after ${i} ticks of ${n}`); }
    await screen("ticks-three");
    await js(`document.querySelector('#board [data-key="/subtitle"]').click()`); await until(`document.querySelector("#board .edit input")`);
    await js(`{ const i = document.querySelector("#board .edit input"); i.value = "Hot questions."; i.dispatchEvent(new Event("input")); document.querySelector("#board .edit").requestSubmit(); }`);
    await until(`!document.querySelector("#board .edit")`); await wait(400); check(await left() <= n - 3, "after a change the lines that were read are to be read again");
  },
  /* A game this project ships, in the page's player, by its keys. */
  async player() {
    const wasm = readFileSync(join(HERE, "../../wasm/stuck/released/tapsquare-5.16.0.wasm")).toString("base64");
    const got = await js(`(async () => {
      const {Player} = await import("/player.js"), c = document.createElement("canvas"), m = await WebAssembly.compile(Uint8Array.from(atob("${wasm}"), x => x.charCodeAt(0)));
      c.id = "tried"; c.style = "position:fixed;left:0;top:0;z-index:9"; document.body.append(c);
      const p = new Player(c, m, {pages: []}, 320, 210), was = p.said().join(); p.keys("Enter", true); p.keys("Enter", false);
      await new Promise(r => setTimeout(r, 400)); const now = p.said().join(); p.close(); return [was, now];
    })()`);
    check(/Tap Square/.test(got[0]) && /Score 0/.test(got[1]), "Tap Square does not start: " + got); await screen("tapsquare"); await js(`document.getElementById("tried").remove()`);
  }
};
const SHAPES = [["laptop", 1280, 800, false, false], ["laptop-dark", 1280, 800, true, false], ["phone", 390, 844, false, true], ["phone-dark", 390, 844, true, true], ["small", 320, 640, false, true]];

const port = await freePort(), debug = await freePort(), home = mkdtempSync(join(tmpdir(), "walk-page-"));
base = `http://127.0.0.1:${port}/`;
if (OUT) mkdirSync(OUT, {recursive: true});
const CONSOLE = process.argv.includes("--console") ? process.argv[process.argv.indexOf("--console") + 1] : join(home, "none");
const CARD = join(home, "card"), how = LIVE ? [...(process.argv.includes("--no-ai") ? [] : arg("model") ? ["--model", arg("model")] : ["--stand-in"]), "--card", CARD, "--games", join(home, "games"), "--engine", ENGINE, "--console", CONSOLE] : ["--replay", ...(SLOW ? [] : ["--quick"])];
mkdirSync(CARD);
const server = spawn(process.platform === "win32" ? "python" : "python3", [join(HERE, "talk_server.py"), ...how, "--no-browser", "--port", String(port)], {stdio: ["ignore", "ignore", "pipe"], env: {...process.env, BRAINO_VOICE: "stand-in"}});
let wrong = "";
server.stderr.on("data", d => { wrong += d; process.stderr.write(d); });
const browser = chrome(["--headless=new", `--remote-debugging-port=${debug}`, `--user-data-dir=${home}`, "--no-first-run", "--no-default-browser-check", "--disable-gpu", "--disable-extensions", "--mute-audio", ...(process.env.CI ? ["--no-sandbox"] : []), "about:blank"]);
try {
  for (let n = 0; n < 150; n++) { try { await fetch(`http://127.0.0.1:${port}/page.json`); break; } catch { await wait(100); } }   // it is up first
  await open(debug);
  walks: for (let turn = 0; turn < +(arg("times") || 1); turn++) for (const [name, w, h, dark, phone] of SHAPES) for (const [walk, go] of Object.entries(LIVE ? LIVE_WALKS : WALKS)) {
    if (ONLY && !ONLY.split(",").some(o => `${name}-${walk}`.includes(o))) continue;
    if ((phone || dark) && ["keys", "play", "player"].includes(walk)) continue;
    where = `${name}-${walk}`; shots = 0; width = w; console.log(where);
    await send("Emulation.setDeviceMetricsOverride", {width: w, height: h, deviceScaleFactor: 1, mobile: phone});
    await send("Emulation.setEmulatedMedia", {features: [{name: "prefers-color-scheme", value: dark ? "dark" : "light"}]});
    await send("Page.navigate", {url: base});
    try {
      await until(`document.querySelector("#gate input") || document.getElementById("mic-words")?.textContent`, "the page"); await fresh(); faults.length = 0; if (walk !== "adult") await enter(); await go();
    } catch (e) {
      fail(e.message);
      if (e.still) { console.log("    " + await whereIsIt()); break walks; }
      if (OUT) { try { await screen("stopped"); } catch { /* the page is gone */ } } }
    while (faults.length) fail(faults.shift());
    while (others.length) fail("asked another address: " + others.shift());
  }
} finally {
  try { await Promise.race([send("Browser.close"), wait(2000)]); } catch { /* it is gone */ } finally { browser.kill(); }
  server.kill();
  await wait(1800);
  try { rmSync(home, {recursive: true, force: true, maxRetries: 5}); } catch { say("left " + home); }
}
if (wrong) fail("the server said: " + wrong);
console.log(fails ? `walk_page: ${fails} wrong` : "walk_page: every screen is as it should be");
process.exit(fails ? 1 : 0);
