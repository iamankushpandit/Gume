# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The coding model: llama.cpp's llama-server, on this computer, and nothing else.

Setup downloads llama.cpp's CPU build for this system (MIT licence, about
25 MB) and one GGUF model file into .game-maker/. The game maker starts
llama-server on 127.0.0.1 only and talks to it there, so once setup is done
nothing goes to the internet. A graphics card is never needed: the Windows
and Linux builds are CPU-only, and on a Mac with Apple Silicon llama.cpp
uses the built-in GPU by itself.

The model is chosen from the computer's memory, smallest first, all under
Apache-2.0 so that a game written with one can be relicensed under the
contribution terms in NOTICE.md:

    under 10 GB   Qwen2.5-Coder 1.5B Instruct, Q4_K_M   0.99 GB
    otherwise     Qwen2.5-Coder 7B Instruct,   Q4_K_M   4.68 GB  (the default)
    "big"         Qwen3-Coder 30B-A3B Instruct, Q4_K_M 18.6 GB   (asked for)

"big" is a mixture of experts: 30B parameters, about 3B used a token, so on a
CPU it writes faster than the 7B, but it needs 32 GB of memory and an 18.6 GB
download, so it is only used when asked for (setup --model big). Qwen2.5-
Coder 3B is left out on purpose: it is under the Qwen Research Licence,
which does not allow commercial use.

BRAINO_MODEL_URL points the game maker at an OpenAI-compatible server
already running on this computer (llama-server or Ollama's /v1) instead, with
BRAINO_MODEL naming the model there. Ollama's /v1 takes no options, so give
it a model made with "PARAMETER num_ctx 16384" in its Modelfile: its default
context of 4096 tokens cuts the brief short.
"""

import json
import os
import secrets
import socket
import subprocess
import threading
import time
import urllib.error
import urllib.request
from pathlib import Path

import local

# llama.cpp, one build for every platform; the checksums are the release's.
LLAMA_TAG = "b13171"
LLAMA_BUILDS = {
    ("Windows", "AMD64"): ("llama-b13171-bin-win-cpu-x64.zip", 25741203,
                           "5d91f747a77f5418ba825ec7f6b7a51c31fdbada720a51ad6ba3c3982525fbef"),
    ("Windows", "ARM64"): ("llama-b13171-bin-win-cpu-arm64.zip", 13681975,
                           "ce9979d10ef19cda45ffcec16fe32ccb390ab25b3316ddf2ccf4246cbbd12c98"),
    ("Darwin", "arm64"): ("llama-b13171-bin-macos-arm64.tar.gz", 17281988,
                          "2aabc6be47f7287c30c734c6af2118a765b8e1db17bde84af3a34c134561d84b"),
    ("Darwin", "x86_64"): ("llama-b13171-bin-macos-x64.tar.gz", 12864698,
                           "bae9cd399cb4d676a85c736edbc7c0ef4e186a5be615efd0b8d17bdaaff04b86"),
    ("Linux", "x86_64"): ("llama-b13171-bin-ubuntu-x64.tar.gz", 23947989,
                          "9dfd06783e12d2d03db426fa77497f380acea847b8b3ce1c24b9d6b11b401e9b"),
    ("Linux", "aarch64"): ("llama-b13171-bin-ubuntu-arm64.tar.gz", 19460825,
                           "3e4742f96a224d3e28f5eddb9e35dbe69927e63f9abde50fd42231038c4e237d"),
}

HF = "https://huggingface.co/%s/resolve/main/%s"
MODELS = {
    "small": {"title": "Qwen2.5-Coder 1.5B Instruct (Q4_K_M)", "licence": "Apache-2.0",
              "repo": "bartowski/Qwen2.5-Coder-1.5B-Instruct-GGUF",
              "file": "Qwen2.5-Coder-1.5B-Instruct-Q4_K_M.gguf", "size": 986048800,
              "sha256": "f530705d447660a4336c329981af164b471b60b974b1d808d57e8ec9fe23b239"},
    "default": {"title": "Qwen2.5-Coder 7B Instruct (Q4_K_M)", "licence": "Apache-2.0",
                "repo": "bartowski/Qwen2.5-Coder-7B-Instruct-GGUF",
                "file": "Qwen2.5-Coder-7B-Instruct-Q4_K_M.gguf", "size": 4683074336,
                "sha256": "1664fccab734674a50763490a8c6931b70e3f2f8ec10031b54806d30e5f956b6"},
    "big": {"title": "Qwen3-Coder 30B-A3B Instruct (Q4_K_M)", "licence": "Apache-2.0",
            "repo": "unsloth/Qwen3-Coder-30B-A3B-Instruct-GGUF",
            "file": "Qwen3-Coder-30B-A3B-Instruct-Q4_K_M.gguf", "size": 18556689568,
            "sha256": "fadc3e5f8d42bf7e894a785b05082e47daee4df26680389817e2093056f088ad"},
}
CHOICE_FILE = local.WORK / "model.json"
SPEED_FILE = local.WORK / "speed.json"


def llama_build():
    import platform
    return LLAMA_BUILDS.get((platform.system(), platform.machine().replace("amd64", "AMD64")))


def choose(ram_gb):
    """'small', 'default' or 'big': what setup chose, else what this memory fits."""
    try:
        return json.loads(CHOICE_FILE.read_text())["model"]
    except (OSError, ValueError, KeyError):
        pass
    return "small" if (ram_gb or 8) < 10 else "default"


def describe(key):
    m = MODELS[key]
    return "%s, %s, %.1f GB" % (m["title"], m["licence"], m["size"] / 1e9)


def model_path(key):
    return local.WORK / "models" / MODELS[key]["file"]


def server_exe():
    names = ("llama-server.exe",) if local.IS_WINDOWS else ("llama-server",)
    for p in (local.RUNTIME / "llama").rglob("*"):
        if p.name in names:
            return p
    return None


_server = _door = None


def door():
    """(port, key) of the server this program starts: a port that is free now
    and a key made now, both anew at each start. A page of some website, open
    in the same browser, can reach a port of this computer; without the key
    the server answers it nothing."""
    global _door
    if not _door:
        with socket.socket() as s:
            s.bind(("127.0.0.1", 0))
            _door = s.getsockname()[1], secrets.token_urlsafe(32)
    return _door


def base_url():
    return (os.environ.get("BRAINO_MODEL_URL") or "http://127.0.0.1:%d/v1" % door()[0]).rstrip("/")


def _asking(path, data=None):
    """A request to the server, with the key where it is our own."""
    head = {"Content-Type": "application/json"} if data else {}
    if not os.environ.get("BRAINO_MODEL_URL"):
        head["Authorization"] = "Bearer " + door()[1]
    return urllib.request.Request(base_url() + path, data=data, headers=head)


def running():
    if not os.environ.get("BRAINO_MODEL_URL") and (_server is None or _server.poll() is not None):
        return False            # whatever has that port, it is not ours
    try:
        with urllib.request.urlopen(_asking("/models"), timeout=3) as r:
            r.read()
        return True
    except (urllib.error.URLError, OSError, ValueError):
        return False


def start(key, log):
    """llama-server on 127.0.0.1, unless ours is running already. Returns True
    once it answers. The key goes in its environment and not on its command
    line, which every program of this computer can read."""
    global _server
    if running():
        return True
    if os.environ.get("BRAINO_MODEL_URL"):
        log("Nothing answers at %s." % base_url())
        return False
    exe, path = server_exe(), model_path(key)
    if not exe or not path.exists():
        log("The model is not set up yet: run setup again.")
        return False
    threads = max(1, (os.cpu_count() or 2) // 2)   # the physical cores, roughly
    argv = [str(exe), "-m", str(path), "--host", "127.0.0.1", "--port", str(door()[0]),
            "-c", "16384", "-t", str(threads), "--no-webui", "--offline"]
    log("Starting the model: %s" % describe(key))
    _server = subprocess.Popen(argv, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                               cwd=str(exe.parent), env=dict(os.environ, LLAMA_API_KEY=door()[1]), **local.no_window())
    local.ends_with_this_process(_server)
    for _ in range(240):            # a big model takes a while to read from disk
        if running():
            return True
        if _server.poll() is not None:
            log("The model stopped as it started (exit %s)." % _server.returncode)
            stop()
            return False
        time.sleep(1)
    return False


def stop():
    global _door
    if _server and _server.poll() is None:
        _server.terminate()
    _door = None                # the next start has another port and another key


def speeds():
    """What this computer measured last time: tokens a second read and written."""
    try:
        return json.loads(SPEED_FILE.read_text())
    except (OSError, ValueError):
        return {}


def estimate(prompt_tokens, answer_tokens):
    """Seconds this request should take, from the last measured speeds; None
    the first time."""
    s = speeds()
    if not s.get("read") or not s.get("write"):
        return None
    return prompt_tokens / s["read"] + answer_tokens / s["write"]


def chat(key, messages, log, max_tokens=6000, temperature=0.2, expect_tokens=None,
         tell=None):
    """Ask the model; stream its answer, with a progress line every 10 s.

    tell(done), where given, hears how far the answer is, from 0 to 1, about
    once a second while it is written. Returns (text, stats): tokens read and written, seconds, and both speeds.
    """
    name = os.environ.get("BRAINO_MODEL", MODELS[key]["file"])
    body = {"model": name, "messages": messages, "stream": True,
            "max_tokens": max_tokens, "temperature": temperature,
            "stream_options": {"include_usage": True}}
    req = _asking("/chat/completions", json.dumps(body).encode("utf-8"))
    prompt_chars = sum(len(m["content"]) for m in messages)
    prompt_guess = prompt_chars // 3
    eta = estimate(prompt_guess, expect_tokens or 1500)
    log("  the model is reading (about %d tokens)%s"
        % (prompt_guess, "; this should take about %s in all" % _minutes(eta) if eta else
           "; the first time, nothing says how long that takes"))
    started = time.time()
    first, parts, chunks, usage, last, told = None, [], 0, None, started, started
    # Nothing streams while the model reads, so say it is still at it.
    reading = threading.Event()

    def heartbeat():
        while not reading.wait(15):
            try:
                log("  ... still reading, %s so far" % _minutes(time.time() - started))
            except local.Cancelled:
                return
    threading.Thread(target=heartbeat, daemon=True).start()
    with urllib.request.urlopen(req, timeout=7200) as r:
        for raw in r:
            line = raw.decode("utf-8").strip()
            if not line.startswith("data:"):
                continue
            data = line[5:].strip()
            if data == "[DONE]":
                break
            msg = json.loads(data)
            if msg.get("usage"):
                usage = msg["usage"]
            for choice in msg.get("choices") or []:
                piece = (choice.get("delta") or {}).get("content") or ""
                if piece:
                    if first is None:
                        first = time.time()
                        reading.set()
                        log("  the model read the brief in %s and is writing..."
                            % _minutes(first - started))
                    parts.append(piece)
                    chunks += 1
            if tell and time.time() - told > 1:
                told = time.time()
                tell(min(1.0, chunks / (expect_tokens or 1500)))
            if time.time() - last > 10:
                last = time.time()
                written = time.time() - (first or time.time())
                rate = chunks / written if written > 1 else 0
                left = ""
                if rate and expect_tokens and chunks < expect_tokens:
                    left = ", about %s left" % _minutes((expect_tokens - chunks) / rate)
                log("  ... %d lines, %d tokens, %.1f tokens/s%s"
                    % ("".join(parts).count("\n"), chunks, rate, left))
    reading.set()
    end = time.time()
    written = (usage or {}).get("completion_tokens") or chunks
    read = (usage or {}).get("prompt_tokens") or prompt_guess
    reading, writing = (first or end) - started, end - (first or started)
    stats = {"tokens": written, "prompt_tokens": read, "seconds": round(end - started, 1),
             "read_per_second": round(read / reading, 1) if reading > 0.5 else None,
             "tokens_per_second": round(written / writing, 1) if writing > 0.5 else 0.0}
    if stats["read_per_second"] and stats["tokens_per_second"] and written > 50:
        SPEED_FILE.write_text(json.dumps({"read": stats["read_per_second"],
                                          "write": stats["tokens_per_second"]}))
    return "".join(parts), stats


def _minutes(seconds):
    seconds = int(seconds)
    if seconds < 90:
        return "%d s" % seconds
    return "%d min" % round(seconds / 60)
