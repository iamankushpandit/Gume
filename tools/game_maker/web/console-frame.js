// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A whole Braino console in the page: src/ as every console runs it, built for
 * a browser (host/web/), with the game's folder on a card of its own in memory.
 * It starts, finds the game on its card by its listing and opens it. Nothing
 * here draws or decides anything: the panel's picture is copied to the canvas,
 * and a finger and the keys go the other way.
 *
 *   /console.html?id=<id>&from=/api/game/<id>/<version>&w=320&h=240&drag=0
 *
 * It tells the page around it {console: "running" | "failed" | "keys"}: "keys"
 * when an arrow is pressed in a game that is drawn or dragged, which no console
 * plays by keys. {play: <from>} from the page is another version of the game.
 * The one player is this console's administrator, who may open any game. */

let id = new URLSearchParams(location.search).get("id");
const ask = new URLSearchParams(location.search), drag = ask.get("drag") === "1";
let from = ask.get("from");
const canvas = document.getElementById("panel"), c = canvas.getContext("2d", {alpha: false});
const tell = what => parent.postMessage({console: what, from}, location.origin);
const fail = why => { console.warn("console:", why); tell("failed"); };

const file = async name => { const r = await fetch(`${from}/${name}`); if (!r.ok) throw Error(name); return new Uint8Array(await r.arrayBuffer()); };
let M, W = 0, H = 0, shown = -1, touched = performance.now(), running = false;

/* The serial console, as a cable would use it. */
const send = line => M._braino_web_input(M.stringToNewUTF8(line + "\n"));
let tries = 0, up = false, instead = "";      // instead: what was asked for while it was still starting
function answered(why) {
  up = true;
  if (instead) { const next = instead; instead = ""; play(next); }
  else if (why) fail(why);
  else { running = true; tell("running"); }
}
function heard(line) {
  if (/^\[boot\]/.test(line) && !tries) { tries = 1; setTimeout(() => send("unlock 0000"), 50); }
  else if (/^ok unlocked=/.test(line)) ["set brightness 100", "set saver 300", "wasm " + id].forEach(send);
  else if (/^ok running=/.test(line)) answered();
  else if (/^err (failed|dimmed|hidden|nofolder)/.test(line)) ++tries < 10 ? setTimeout(() => send("wasm " + id), 300) : answered(line);
  else if (/^\[wasm\].*(ended|not started)/.test(line)) console.warn(line);
}

function draw() {
  requestAnimationFrame(draw);
  if (!running) return;
  const n = M._braino_web_frame_count();
  if (n === shown) return;
  shown = n;
  const at = M._braino_web_frame();
  // A copy: the picture is in memory the console's own thread writes.
  c.putImageData(new ImageData(new Uint8ClampedArray(M.HEAPU8.slice(at, at + W * H * 4).buffer), W, H), 0, 0);
}

/* Five minutes untouched and a console shows its saver, and its lock screen
 * after it. Here it starts again instead, with the next press. */
const REST = 280000;
function awake() {
  const now = performance.now(), long = now - touched > REST;
  touched = now;
  if (long) location.reload();
  return !long;
}
function finger(e, down) {
  const r = canvas.getBoundingClientRect();
  M._braino_web_pointer(+down, Math.max(0, Math.min(W - 1, (e.clientX - r.left) / r.width * W | 0)), Math.max(0, Math.min(H - 1, (e.clientY - r.top) / r.height * H | 0)));
}
let held = false;
canvas.addEventListener("pointerdown", e => { if (!running || !awake()) return; canvas.setPointerCapture(e.pointerId); held = true; finger(e, true); });
canvas.addEventListener("pointermove", e => { if (held) finger(e, true); });
for (const end of ["pointerup", "pointercancel"]) canvas.addEventListener(end, e => { if (held) { held = false; finger(e, false); } });
const KEYS = ["ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "Enter", "Escape"];
for (const [type, down] of [["keydown", 1], ["keyup", 0]]) addEventListener(type, e => {
  const k = KEYS.indexOf(e.key === " " ? "Enter" : e.key);
  if (k < 0 || !running || e.repeat) return;
  e.preventDefault();
  if (drag && k < 4) { if (down) tell("keys"); return; }
  if (awake()) M._braino_web_key(k, down);
});

const put = async () => {
  const [listing, code] = await Promise.all([file("game.txt"), file("game.wasm")]);
  id = /^id = ([a-z0-9]+)/m.exec(new TextDecoder().decode(listing))?.[1] || id;      // a new name is a new folder, and the console looks at both
  const at = "/braino/apps/" + id;
  return () => { M.FS.mkdirTree(at + "/saves"); M.FS.writeFile(at + "/game.wasm", code); M.FS.writeFile(at + "/game.txt", listing); };
};
async function play(next) {
  try {
    from = next;
    const write = await put();
    if (from !== next) return;             // another was asked for while this one was fetched
    write();
    running = false; tries = 1; send("wasm stop"); send("wasm " + id);
  } catch (no) { fail(no.message); }
}
addEventListener("message", e => {
  if (e.origin !== location.origin || !e.data.play) return;
  if (up) play(e.data.play); else instead = e.data.play;
});

try {
  if (!crossOriginIsolated) throw Error("this browser gives the page no second thread");
  const write = await put();
  M = window.Module = {
    brainoEnv: {BRAINO_PANEL: `${ask.get("w") * 2}x${ask.get("h") * 2}`, BRAINO_UI_SCALE: "2", BRAINO_DATA_DIR: "/braino"},
    locateFile: name => "/console/" + name,
    mainScriptUrlOrBlob: "/console/braino-web.js",
    print: heard, printErr: line => console.debug(line), onAbort: why => fail("it stopped: " + why),
    preRun: [write],
    onRuntimeInitialized() {
      const size = () => { W = M._braino_web_frame_size(0); H = M._braino_web_frame_size(1); };
      const wait = setInterval(() => { size(); if (running) { clearInterval(wait); canvas.width = W; canvas.height = H; shown = -1; } }, 30);
      draw();
    }
  };
  const s = document.createElement("script");
  s.src = "/console/braino-web.js"; s.onerror = () => fail("no console here"); document.body.append(s);
} catch (e) { fail(e.message); }
