# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.
"""The driver for the PC build, which is also the Raspberry Pi's, the RG40XX
V's and Android's program: `braino` from host/, pressed through its remote
page as a phone presses it and read from its output. tools/driver.py says what
a driver is.

The program says what is on screen itself (BRAINO_WALK_LOG=1:
host/src/HostInput.cpp). It has to be a test build, configured with
-DBRAINO_TEST_HOOKS=ON: only that one takes the pairing code typed here
(BRAINO_PHONE_CODE), and a start on any other fails at once."""

from __future__ import annotations

import base64
import json
import os
import queue
import signal
import socket
import struct
import subprocess
import threading
import time
from pathlib import Path

from driver import ANSWER_WAIT, ARROWS, START_WAIT, Driver

# The code a phone types before the console takes its remote keys. The
# program is given it (BRAINO_PHONE_CODE) rather than drawing one, so a run
# can type it; it is a test value, not anybody's PIN. Only a build
# configured with -DBRAINO_TEST_HOOKS=ON reads the variable, so that is the
# build this starts.
PAIRING_CODE = "5307"


def free_port() -> int:
    """A TCP port nothing is listening on just now, as the program binds it:
    on every address."""
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("", 0))
        return s.getsockname()[1]


class Remote:
    """A phone on the remote page: the WebSocket, and only what the page sends."""

    def __init__(self, port: int):
        self.sock = socket.create_connection(("127.0.0.1", port), timeout=5)
        key = base64.b64encode(os.urandom(16)).decode()
        self.sock.sendall((f"GET /ws HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\n"
                           f"Connection: Upgrade\r\nSec-WebSocket-Key: {key}\r\n"
                           f"Sec-WebSocket-Version: 13\r\n\r\n").encode())
        head = b""
        while b"\r\n\r\n" not in head:
            head += self.sock.recv(1024)
        if b" 101 " not in head:
            raise RuntimeError(head.decode(errors="replace"))
        self.sock.settimeout(None)
        self.stage: dict = {}        # what the party game last told this phone
        self.look: dict = {}         # the colours on the console's screen, as last told
        self.answers = 0             # "you" messages: one for each hello the program has handled
        self.paired = False          # whether the console takes this phone's remote keys
        self.heard = threading.Condition()
        self.sending = threading.Lock()
        self.deaf = False            # a phone out of range or battery: its connection is there, and nobody answers
        self.open = True
        threading.Thread(target=self._read, daemon=True).start()
        self.send("hello 0")

    def _read(self):
        buf = b""
        try:
            while True:
                more = self.sock.recv(4096)
                if not more:
                    return
                buf += more
                while len(buf) >= 2:
                    size, at = buf[1] & 0x7F, 2
                    if size == 126:
                        size, at = int.from_bytes(buf[2:4], "big"), 4
                    if len(buf) < at + size:
                        break
                    asked = buf[0] & 0x0F == 0x9
                    body, buf = buf[at:at + size], buf[at + size:]
                    if asked:
                        self.answer_ping()
                    if body.startswith(b'{"t":"state"'):
                        said = json.loads(body)
                        self.stage = said.get("stage") or {}
                        self.look = said.get("look") or self.look
                    elif body.startswith(b'{"t":"paired"'):
                        with self.heard:
                            self.paired = True
                            self.heard.notify_all()
                    elif body.startswith(b'{"t":"you"'):
                        with self.heard:
                            self.paired = self.paired or bool(json.loads(body).get("paired"))
                            self.answers += 1
                            self.heard.notify_all()
        except (OSError, ValueError):
            pass
        finally:
            with self.heard:
                self.open = False
                self.heard.notify_all()

    def sync(self):
        """Until the program has handled everything this phone sent before.

        The program reads a phone's messages on its main loop, all that have
        arrived at once, and then reads the keys held (HostPlatform::service).
        A press and its release that arrive between two turns of the loop are
        read as nothing held at all, which is how a busy machine lost keys.
        A hello is answered from that same loop, in order, so its answer says
        the program has turned at least once since. Only for a phone that
        has not taken a seat: a hello would drop a seated phone's token."""
        with self.heard:
            want = self.answers + 1
        self.send("hello 0")
        end = time.monotonic() + ANSWER_WAIT
        with self.heard:
            while self.answers < want:
                left = end - time.monotonic()
                if left <= 0 or not self.open:
                    raise RuntimeError("the program stopped answering the remote page")
                self.heard.wait(left)

    def pair(self):
        """Type the TV's code, as a phone does before it is the remote, and
        wait for the console's answer to it: a "you" answering an earlier
        hello can still arrive saying the phone is not paired."""
        self.send(f"pair {PAIRING_CODE}")
        end = time.monotonic() + ANSWER_WAIT
        with self.heard:
            while not self.paired:
                left = end - time.monotonic()
                if left <= 0 or not self.open:
                    raise RuntimeError("the console did not take the pairing code")
                self.heard.wait(left)

    def send(self, text: str):
        data = text.encode()
        mask = os.urandom(4)
        body = bytes(b ^ mask[i % 4] for i, b in enumerate(data))
        with self.sending:
            self.sock.sendall(struct.pack("!BB", 0x81, 0x80 | len(data)) + mask + body)

    def answer_ping(self):
        """The console asks each page for a sign of life; a browser answers."""
        if not self.deaf:
            with self.sending:
                self.sock.sendall(b"\x8a\x80" + os.urandom(4))


class Console(Driver):
    platform = "PC"
    cannot = {}

    def __init__(self, binary: str, data: Path, panel: str, port: int | None = None, pose: str | None = None,
                 log: Path | None = None, extra: dict | None = None,
                 phone: type[Remote] = Remote):
        super().__init__()
        self.data = data
        self.log = log.open("w", encoding="utf-8") if log else None
        self.saved: "queue.Queue[str]" = queue.Queue()
        self.words: list[str] = []   # what the program drew, with BRAINO_WORDS_LOG (tools/walk_consoles_test.py)
        # Only what this run says: a BRAINO_ variable left in the shell -- a
        # shared BLE loopback folder, a cards folder, a data folder -- would
        # join this program to another one, or to somebody's own console.
        env = {k: v for k, v in os.environ.items() if not k.startswith("BRAINO_")}
        env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", BRAINO_DATA_DIR=str(data),
                   BRAINO_PANEL=panel, BRAINO_PHONES="listen", BRAINO_PHONE_CODE=PAIRING_CODE,
                   BRAINO_WALK_LOG="1", BRAINO_SEED="7",
                   # No interface has this name. A computer that is on Wi-Fi
                   # through its own system would have the setup say so.
                   BRAINO_WIFI_IFACE="no-radio",
                   ASAN_OPTIONS="detect_leaks=0:abort_on_error=0:handle_abort=1", UBSAN_OPTIONS="print_stacktrace=1")
        if pose:
            env["BRAINO_POSE"] = pose   # a motion sensor: Settings offers Auto, the header a rotation lock
        env.update(extra or {})         # what one caller says on top, by name
        # A port chosen here can be taken by another program before this one
        # binds it, so each try is checked against what the program says.
        for attempt in range(1 if port else 5):
            self.port = port or free_port()
            env["BRAINO_PHONES_PORT"] = str(self.port)
            self.proc = self.launch(binary, env)
            # The port this try says it serves, -1 for none, or None once its
            # output has ended. A queue a try, so the end of one that was
            # killed is never read as the end of the next.
            says: "queue.Queue[int | None]" = queue.Queue()
            threading.Thread(target=self._read, args=(self.proc, says), daemon=True).start()
            why = f"never served its remote page in {START_WAIT:.0f} seconds"
            try:
                serving = says.get(timeout=START_WAIT)
                if serving is None:
                    why = "stopped before it served its remote page"
            except queue.Empty:
                serving = None
            if serving == self.port:
                self.says = says        # and what it says next time, for restarts()
                break
            if serving is None:
                try:
                    why += f" (status {self.proc.wait(timeout=2)})"
                except subprocess.TimeoutExpired:
                    pass
            self.proc.kill()
            self.proc.wait()
            if serving is None:
                raise RuntimeError(f"the program {why}:\n" + "\n".join(self.lines))
            print(f"  port {self.port} was taken; the program would have served {serving} instead", flush=True)
            if port:
                raise RuntimeError(f"port {port} is taken: leave out --port and a free one is chosen")
            self.lines.clear()
            self.bad.clear()
        else:
            raise RuntimeError("no free port could be kept for the remote page")
        print(f"  remote page on port {self.port}", flush=True)
        # Only a test build takes the code it is given (issue 57); any other
        # draws its own, which no script can type.
        if not any("the pairing code was fixed by BRAINO_PHONE_CODE" in line for line in self.lines):
            self.proc.kill()
            raise RuntimeError("this build draws its own pairing code: configure it with "
                               "-DBRAINO_TEST_HOOKS=ON, which only a test build has")
        self.phone_kind = phone
        self.remote = phone(self.port)
        self.remote.sync()
        self.remote.pair()

    def launch(self, binary: str, env: dict) -> subprocess.Popen:
        """Start the program with these variables: its console on the
        process's standard input and output, its page on self.port here."""
        return subprocess.Popen([binary], env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, errors="replace")

    def _read(self, proc: subprocess.Popen, says: "queue.Queue[int | None]"):
        self._lines(proc, says)
        says.put(None)                  # the program's output has ended

    def _lines(self, proc: subprocess.Popen, says: "queue.Queue[int | None]"):
        for line in proc.stdout:
            if proc is not self.proc:
                return                  # a try that lost its port, killed
            line = line.rstrip("\n")
            if line.startswith("[phones] serving the controller page on port "):
                says.put(int(line.rsplit(" ", 1)[1]))
            elif line.startswith("[phones] the page could not listen"):
                says.put(-1)
            elif line.startswith("[host] panel ") and ": laid out on " in line:
                self.size = tuple(int(v) for v in line.rsplit(" ", 1)[1].split("x"))
            elif line.startswith("[words] "):
                self.words.append(line[8:])
                continue
            if self.hear(line) and "[host] saved " in line:
                self.saved.put(line.split("saved ", 1)[1].split(",")[0])

    def restarts(self, act):
        """Do `act`, which makes the program start itself again, and wait for
        it to serve its page once more: the same process and the same port, so
        only the phone has to come back. The press that does it never gets its
        answer, which is what tells the two apart."""
        try:
            act()
        except (RuntimeError, OSError):
            pass
        try:
            serving = self.says.get(timeout=START_WAIT)
        except queue.Empty:
            raise RuntimeError("the program did not start again") from None
        if serving is None:
            raise RuntimeError("the program stopped instead of starting again")
        if serving != self.port:
            raise RuntimeError(f"started again, the program serves its page on {serving}, not {self.port}")
        self.turning = False
        self.remote = self.phone_kind(self.port)
        self.remote.sync()
        self.remote.pair()

    def press(self, key: str, hold: float = 0.07):
        """Down until it has been read held, then up until it has been read
        let go: neither half can be lost to a slow frame, and the next press
        of the same key is a new press.

        An arrow is the host's alone (it moves the selector in
        HostInput::stepFocus(), which takes each press once as it went
        down, held or not by the time it looks: host/src/HostFrameTaps.h),
        so once the host has read it held it stays down for `hold` and no
        longer: held for two of the firmware's turns, an arrow can repeat
        when the machine is busy. go() therefore works out its way again
        after every arrow and presses until it arrives, and nothing else
        walks a path by hand. Every other key reaches the
        firmware, which reads it once a loop, so it is held for two of
        those first."""
        self.remote.send(f"key {key} 1")
        self.remote.sync()
        if key not in ARROWS:
            self.turn(2)
        time.sleep(hold)
        self.remote.send(f"key {key} 0")
        self.remote.sync()
        if key not in ARROWS:
            self.turn(2)
        self.settle()

    def touch(self, x: float, y: float, hold: float = 0.12):
        """A finger on the phone's touch pad at (x, y), each 0..1 across and
        down the television's screen, for `hold` seconds and lifted: the
        page's "t d" and "t u", read held and let go as a key is."""
        self.remote.send(f"t d {round(x * 1000)} {round(y * 1000)}")
        self.remote.sync()
        self.turn(2)
        time.sleep(hold)
        self.remote.send("t u")
        self.remote.sync()
        self.turn(2)
        self.settle()

    def tap(self, x: int, y: int, hold: float = 0.4):
        """A finger on the glass at pixel (x, y) of the frame: the host's own
        @tap, for a console started with BRAINO_HOST_COMMANDS. touch() is a
        share of a screen that lies on its side, so on one held upright this
        is the finger."""
        self.command(f"@tap {x} {y} {int(hold * 1000)}")
        self.turn(2)
        time.sleep(hold)
        self.turn(2)
        self.settle()

    def command(self, text: str):
        self.proc.stdin.write(text + "\n")
        self.proc.stdin.flush()

    def snap(self) -> Path | None:
        while not self.saved.empty():
            self.saved.get()
        return self.snap_again()

    def snap_again(self) -> Path | None:
        """snap(), for a caller that takes one after another and reads each."""
        self.proc.send_signal(signal.SIGUSR1)
        try:
            return Path(self.saved.get(timeout=ANSWER_WAIT))
        except queue.Empty:
            return None

    def phone(self) -> Remote:
        """Another phone on the console's page, not paired and with no seat."""
        return Remote(self.port)

    def ground(self) -> str:
        """What the theme on the screen is drawn on, as every phone is told it."""
        self.turn(2)
        self.remote.sync()
        return self.remote.look.get("bg", "")

    def stopped(self) -> str | None:
        status = self.proc.poll()
        return None if status is None else f"status {status}"

    def kill(self):
        if self.proc.poll() is None:
            self.proc.kill()

    def stop(self) -> tuple[str | None, list[str]]:
        tail = list(self.lines)[-25:]
        self.proc.send_signal(signal.SIGTERM)
        try:
            status = self.proc.wait(timeout=15)
        except subprocess.TimeoutExpired:
            self.proc.send_signal(signal.SIGABRT)   # a sanitizer build prints where it was
            time.sleep(4)
            self.proc.kill()
            return "status none: it hung, and had to be killed", list(self.lines)[-45:]
        return (f"status {status}" if status else None), tail
