#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

"use strict";

// The game maker for people who have Node: npx braino-game-maker.
//
// npm may clear its cache at any time, and the maker keeps games and models
// of several gigabytes where it is installed. So this only unpacks the maker
// (maker.tar.gz, the same files the other installers carry) into a folder of
// its own, has setup.sh or setup.ps1 fetch the Python they pin, and starts
// it. What else the maker needs is the first start's, on its own page.
//
// No dependencies, and nothing runs when npm installs it.

const { spawn, spawnSync } = require("child_process");
const crypto = require("crypto");
const fs = require("fs");
const os = require("os");
const path = require("path");

const WINDOWS = process.platform === "win32";
const PACKED = path.join(__dirname, "..", "maker.tar.gz");
const { version: VERSION, computers: COMPUTERS } = require("../package.json");
// Kept by an uninstall that was not told "everything": what was made, and
// what takes long to download.
const KEPT = ["games", "made", "card", "models"];

function die(text) {
  console.error("Braino! Game Maker: " + text);
  process.exit(1);
}

function home() {
  if (process.env.BRAINO_GAME_MAKER_HOME) return path.resolve(process.env.BRAINO_GAME_MAKER_HOME);
  const data = WINDOWS
    ? process.env.LOCALAPPDATA || path.join(os.homedir(), "AppData", "Local")
    : process.env.XDG_DATA_HOME || path.join(os.homedir(), ".local", "share");
  return path.join(data, "braino-game-maker-npm");
}

const DIR = home();
const WORK = path.join(DIR, ".game-maker");
const FILES = path.join(DIR, "game-maker-files.txt");     // what was unpacked, for an update
const STAMP = path.join(DIR, "game-maker-npm.txt");       // which package; written last
const PYTHON = path.join(WORK, "runtime", "python", ...(WINDOWS ? ["python.exe"] : ["bin", "python3"]));
const MAKER = path.join(DIR, "tools", "game_maker");

function canRunHere() {
  if (Number(process.versions.node.split(".")[0]) < 18) die("it needs Node.js 18 or newer.");
  const here = process.platform + "-" + process.arch;
  if (!COMPUTERS.includes(here)) {
    die("it runs on " + COMPUTERS.join(", ") + "; this is " + here + ".");
  }
  // Every program it fetches is built against glibc; Alpine and its like have musl.
  if (!WINDOWS && !process.report.getReport().header.glibcVersionRuntime) {
    die("this Linux has no glibc, which its programs need.");
  }
  if (!WINDOWS && process.getuid() === 0) die("run it as yourself, without sudo.");
}

// Every path is one the package listed, inside DIR.
function removeUnpacked() {
  if (!fs.existsSync(FILES)) return;
  const folders = new Set();
  for (const name of fs.readFileSync(FILES, "utf8").split(/\r?\n/)) {
    const file = path.resolve(DIR, name);
    if (!name || name.endsWith("/") || !file.startsWith(DIR + path.sep)) continue;
    fs.rmSync(file, { force: true });
    for (let up = path.dirname(file); up !== DIR; up = path.dirname(up)) folders.add(up);
  }
  // The deepest first; one that holds something of the person's stays.
  for (const folder of [...folders].sort((a, b) => b.length - a.length)) {
    fs.rmSync(path.join(folder, "__pycache__"), { recursive: true, force: true });   // Python's own
    try { fs.rmdirSync(folder); } catch { /* not empty, or gone */ }
  }
}

function tar(args) {
  // Windows' own tar, not one that came with a Unix shell: that takes C: for a computer's name.
  const program = WINDOWS
    ? path.join(process.env.SystemRoot || "C:\\Windows", "System32", "tar.exe") : "tar";
  const done = spawnSync(program, args, { cwd: DIR, encoding: "utf8", maxBuffer: 1 << 26 });
  if (done.error || done.status !== 0) {
    die("its files could not be unpacked: " + (done.error ? done.error.message : done.stderr.trim()));
  }
  return done.stdout;
}

function pythonPinned() {
  try {
    const text = fs.readFileSync(path.join(MAKER, "setup.sh"), "utf8");
    return text.match(/^(RELEASE|VERSION)=.*$/gm).join(" ");
  } catch {
    return "";
  }
}

function install() {
  const stamp = VERSION + " " + crypto.createHash("sha256").update(fs.readFileSync(PACKED)).digest("hex");
  if (!fs.existsSync(STAMP) || fs.readFileSync(STAMP, "utf8").trim() !== stamp) {
    if (fs.existsSync(path.join(DIR, ".git"))) die(DIR + " is a git checkout; choose another folder.");
    if (fs.existsSync(DIR) && !fs.existsSync(FILES)
        && fs.readdirSync(DIR).some((n) => n !== ".game-maker" && n !== "wasm")) {
      die(DIR + " is there and is not the game maker. Name another folder in BRAINO_GAME_MAKER_HOME.");
    }
    console.log("Putting Braino! Game Maker " + VERSION + " into " + DIR);
    fs.mkdirSync(DIR, { recursive: true });
    fs.rmSync(STAMP, { force: true });
    const names = tar(["-tzf", PACKED]);
    const pinned = pythonPinned();
    removeUnpacked();
    fs.writeFileSync(FILES, names);
    tar(["-xzf", PACKED]);
    // The voice's packages fit one Python only, so a new pin means a new one.
    if (pinned && pinned !== pythonPinned()) {
      fs.rmSync(path.join(WORK, "runtime", "python"), { recursive: true, force: true });
    }
    fs.writeFileSync(STAMP, stamp + "\n");
  }
  if (!fs.existsSync(PYTHON)) {
    // They fetch the Python they pin, check it, and say what is still to come.
    const [program, args] = WINDOWS
      ? ["powershell.exe", ["-NoProfile", "-ExecutionPolicy", "Bypass", "-File", path.join(MAKER, "setup.ps1"), "--status"]]
      : ["sh", [path.join(MAKER, "setup.sh"), "--status"]];
    const done = spawnSync(program, args, { cwd: DIR, stdio: "inherit" });
    if (done.status !== 0 || !fs.existsSync(PYTHON)) die("its Python did not download. Start it again to carry on.");
  }
}

function start(args) {
  const maker = spawn(PYTHON, [path.join(MAKER, "maker.py"), ...args], { cwd: DIR, stdio: "inherit" });
  // Ctrl+C reaches the maker by itself, being in the same terminal; it stops
  // its helpers and ends, and only then does this.
  process.on("SIGINT", () => {});
  process.on("SIGTERM", () => maker.kill("SIGTERM"));
  maker.on("error", (e) => die("it did not start: " + e.message));
  maker.on("exit", (code, signal) => process.exit(signal ? 1 : code));
}

function uninstall(everything) {
  if (!fs.existsSync(FILES) || fs.existsSync(path.join(DIR, ".git"))) die("it is not installed in " + DIR + ".");
  if (everything) {
    fs.rmSync(DIR, { recursive: true, force: true });
    console.log("Removed " + DIR + " and everything in it.");
    return;
  }
  removeUnpacked();
  for (const name of fs.existsSync(WORK) ? fs.readdirSync(WORK) : []) {
    if (!KEPT.includes(name)) fs.rmSync(path.join(WORK, name), { recursive: true, force: true });
  }
  fs.rmSync(STAMP, { force: true });
  fs.rmSync(FILES, { force: true });
  for (const folder of [WORK, DIR]) {
    try { fs.rmdirSync(folder); } catch { /* something is kept */ }
  }
  console.log(fs.existsSync(DIR)
    ? "Removed. The games you made and the models it downloaded are still in " + DIR
      + "\nDelete that folder when you no longer want them."
    : "Removed.");
}

const args = process.argv.slice(2);
if (args[0] === "--version") console.log(VERSION);
else if (args[0] === "where") console.log(DIR);
else if (args[0] === "uninstall") uninstall(args.includes("--everything"));
else if (args[0] === "--help" || args[0] === "-h") {
  console.log("npx braino-game-maker                          install or update it, then open it\n"
    + "npx braino-game-maker --no-start               install or update it only\n"
    + "npx braino-game-maker where                    print the folder it is in\n"
    + "npx braino-game-maker uninstall                remove it, and keep the games made and the models\n"
    + "npx braino-game-maker uninstall --everything   remove those too");
} else {
  canRunHere();
  install();
  if (!args.includes("--no-start")) start(args);
}
