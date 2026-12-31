// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Sound in while the talk button is held, and the maker's voice out.
 *
 * What is heard goes to this computer's own server every half second while the
 * button is held, and is kept neither here nor there once it was heard. Nothing is recorded while the button is
 * up: the microphone itself is let go. */

import {$, W} from "/common.js";

const QUIET_MS = 1200, MOST_MS = 20000, SOFT = .012;

/* ---- the maker's voice ---- */
let on = localStorage.getItem("voice") !== "off", lines = [], player = null;
export const speaking = () => on;
export function setSpeaking(yes) { on = yes; localStorage.setItem("voice", yes ? "on" : "off"); if (!yes) hush(); }
export function hush() { lines = []; player?.pause(); player = null; }
export function say(n) { if (on) { lines.push(n); if (!player) next(); } }
async function next() {
  const n = lines.shift();
  if (n === undefined) { player = null; return; }
  const mine = player = new Audio(`/api/say/${n}.wav`);      // it begins before the whole line is made
  try {
    mine.onended = () => { if (player === mine) next(); };
    await mine.play();
    $("voice").classList.remove("main");
  } catch (e) {
    if (e?.name === "NotAllowedError") {         // the browser wants a press first
      lines = [n]; player = null;
      addEventListener("pointerdown", () => { if (on && !player) next(); }, {once: true});
    } else if (player === mine) next();
  }
}

/* ---- the talk button ---- */
const HALF_SECOND = 16000;                       // bytes of 16 kHz, 16 bits
let mic = null, pieces = [], sent = Promise.resolve(), began = 0, louder = 0, can = null, latched = false, wanted = false;

/* `hearing`: true, false (no hearing yet), or a function that stands in for it
 * in a replayed talk. */
export function setup() {
  const b = $("mic");
  let down = 0;
  const start = () => { if (b.disabled || wanted) return; down = performance.now(); latched = false; listen(); };
  const stop = () => {
    if (!wanted) return;
    if (performance.now() - down < 350 && !latched) { latched = true; words(W.latched); }   // a tap keeps it open
    else finish();
  };
  b.addEventListener("pointerdown", e => { if (e.button) return; b.setPointerCapture(e.pointerId); latched ? finish() : start(); });
  b.addEventListener("pointerup", stop);
  b.addEventListener("pointercancel", stop);
  b.addEventListener("keydown", e => { if ((e.key === " " || e.key === "Enter")) { e.preventDefault(); if (!e.repeat) latched ? finish() : start(); } });
  b.addEventListener("keyup", e => { if (e.key === " " || e.key === "Enter") stop(); });
  b.addEventListener("contextmenu", e => e.preventDefault());
}
const words = t => { $("mic-words").textContent = t; };
/* No adult is here: the microphone is let go and what it had is dropped. */
export function stop() { hush(); if (wanted) drop(); }
export function allow(hearing, rests) {
  can = hearing;
  const no = !hearing || rests;
  if (no && wanted) drop();
  $("mic").disabled = !!no;
  if (!wanted) words(rests ? W.mic_rest : hearing ? W.hold : W.mic_no);
}

async function listen() {
  hush();
  wanted = true; pieces = []; louder = 0; began = performance.now();
  $("mic").classList.add("on"); words(W.listening);
  if (typeof can === "function") return;
  try {
    const stream = await navigator.mediaDevices.getUserMedia({audio: {channelCount: 1, echoCancellation: true, noiseSuppression: true}});
    const sound = new AudioContext();
    await sound.audioWorklet.addModule("/pcm-worklet.js");
    if (!wanted) { stream.getTracks().forEach(t => t.stop()); sound.close(); return; }
    const node = new AudioWorkletNode(sound, "pcm");
    mic = {stream, sound, node};
    let quiet = 0;
    node.port.onmessage = ({data}) => {
      if (!wanted) return;
      pieces.push(data.pcm);
      if (pieces.reduce((n, p) => n + p.byteLength, 0) >= HALF_SECOND) send();
      $("mic").style.setProperty("--loud", Math.min(1, data.loud * 8).toFixed(2));
      const now = performance.now();
      if (data.loud > SOFT) { louder = now; quiet = 0; } else if (!quiet) quiet = now;
      if (now - began > MOST_MS || (latched && louder && quiet && now - quiet > QUIET_MS)) finish();
    };
    sound.createMediaStreamSource(stream).connect(node);
  } catch { drop(); can = false; allow(false); }
}
const give = (path, body) => fetch("/api/talk/hear/" + path, {method: "POST", headers: {"Content-Type": body ? "audio/pcm" : "application/json"}, body: body || "{}"});
/* In their order, one after another. */
function send() {
  const got = new Blob(pieces);
  pieces = [];
  if (got.size) sent = sent.then(() => give("piece", got)).catch(() => { /* the page says so when it finds the server gone */ });
}
function let_go() {
  mic?.stream.getTracks().forEach(t => t.stop());
  mic?.sound.close();
  mic = null; wanted = latched = false;
  $("mic").classList.remove("on"); $("mic").style.removeProperty("--loud");
}
function drop() { let_go(); pieces = []; words(W.hold); if (typeof can !== "function") sent = sent.then(() => give("drop")).catch(() => {}); }
async function finish() {
  let_go();
  words(W.hearing);
  if (typeof can === "function") can();
  else { send(); await (sent = sent.then(() => give("done")).catch(() => {})); }
  setTimeout(() => { if (!wanted && !$("mic").disabled) words(W.hold); }, 900);
}
