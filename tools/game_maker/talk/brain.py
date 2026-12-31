# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The door to the model: llama-server on this computer, and nowhere else.

A Brain answers in a closed shape or not at all: None when it is late, was
stopped, is not there or wrote something that is no JSON. It never raises into
the talk and never writes down what it was asked. It only writes: it is never
asked what somebody meant, what can be made or whether somebody is hurt.

Slot is the one line in front of it, because the server has one slot: a turn
that needs the model stops what was being written behind the talk.
"""

import http.client
import json
import socket
import threading
import time

from . import grammars as g

HERE = ("127.0.0.1", "localhost", "::1")
# Seconds until it is let go. Nobody waits for any of them.
PATIENCE = {"title": 40, "content": 300, "wording": 12, "warm": 180}


class Stop(threading.Event):
    """An event that also does something when it is set: closes the line the
    model is answering on, so a stop is at once and not at the next word."""
    also = None

    def set(self):
        super().set()
        if self.also:
            self.also()


class Brain:
    def __init__(self, port, host="127.0.0.1", coming=lambda: False, key=""):
        """`coming` says whether the model is still being started: until then
        what it is asked waits for it. Refused at once, a talk begun in the
        first seconds was told that nothing could be written. `key` is what
        the server wants to hear before it answers (model.door())."""
        if host not in HERE:
            raise ValueError("The model is on this computer, or it is not used.")
        self.host, self.port, self.coming = host, port, coming
        self.head = {"Content-Type": "application/json", **({"Authorization": "Bearer " + key} if key else {})}

    def can(self):
        """Whether it is worth offering: it is there, or still starting."""
        if self.coming():
            return True
        try:
            socket.create_connection((self.host, self.port), timeout=.3).close()
            return True
        except OSError:
            return False

    def _there(self, stop):
        """Waits while the model is still starting. False: it was stopped."""
        while self.coming():
            if stop.wait(.3):
                return False
        return not stop.is_set()

    def _ask(self, task, prompt, shape, tokens, stop, each=None):
        """Stream one answer; `each` gets the text as it grows."""
        body = {"messages": [{"role": "system", "content": g.RULEBOOK}, {"role": "user", "content": prompt}],
                "response_format": {"type": "json_schema", "json_schema": {"name": task, "strict": True, "schema": shape}},
                "temperature": 0.2 if task == "content" else 0.7, "max_tokens": tokens, "stream": True, "cache_prompt": True}
        if not self._there(stop):
            return None
        text, line = "", http.client.HTTPConnection(self.host, self.port, timeout=PATIENCE[task])
        until = time.monotonic() + PATIENCE[task]
        try:
            line.connect()
            wire = line.sock

            def hang_up():
                try:
                    wire.shutdown(socket.SHUT_RDWR)
                except OSError:
                    pass
            stop.also = hang_up
            line.request("POST", "/v1/chat/completions", json.dumps(body), self.head)
            answer = line.getresponse()
            if answer.status != 200:
                return None
            for raw in answer:
                if stop.is_set() or time.monotonic() > until:
                    return None         # closing the line is what stops the server
                raw = raw.strip()
                if not raw.startswith(b"data:") or raw == b"data: [DONE]":
                    continue
                part = json.loads(raw[5:])["choices"][0].get("delta", {}).get("content") or ""
                text += part
                if each and part:
                    each(text)
            return json.loads(text)
        except (OSError, http.client.HTTPException, ValueError, KeyError, IndexError, TypeError):
            return None
        finally:
            stop.also = None
            line.close()

    def warm(self, stop):
        """The rulebook read once, before anybody needs it: about half a
        minute on a slow computer, and kept by the server after that."""
        self._ask("warm", "TASK title.\n", g.TITLE, 1, stop)

    def title(self, about, stop):
        got = self._ask("title", g.title(about), g.TITLE, 20, stop)
        return got.get("title") if got else None

    def content(self, part, topic, have, many, bins, stop, each, letters="plain"):
        """Every whole item is handed to `each` as soon as it is written."""
        done = [0]

        def grow(so_far):
            found = _whole(so_far)
            for item in found[done[0]:]:
                each(item)
            done[0] = max(done[0], len(found))
        self._ask("content", g.content(part, topic, have, many, bins), g.content_shape(part, many, letters), 60 * many, stop, grow)
        return done[0]

    def wording(self, about, meaning, stop):
        got = self._ask("wording", g.wording(about, meaning), g.WORDING, 40, stop)
        return got.get("say", "") if got else ""


def _whole(text):
    """The complete items of a list still being written."""
    at = text.find("[")
    if at < 0:
        return []
    out, read, at = [], json.JSONDecoder(), at + 1
    while True:
        while at < len(text) and text[at] in " ,\n\t":
            at += 1
        try:
            item, at = read.raw_decode(text, at)
        except ValueError:
            return out
        out.append(item)


class Slot:
    """One thing at a time. ask(rank, work, then): work(stop) runs on the
    slot's own thread, then(result) after it. Lower ranks go first. One of
    rank 0 stops anything that is not, and what is written behind the talk
    (rank 3 and over) is stopped by all before it; it starts again after. With `inline` there is no thread: run()
    does what is waiting, for tests that must come out the same each time."""

    def __init__(self, inline=False):
        self.inline = inline
        self._waiting, self._count, self._now, self._over = [], 0, None, False
        self._some = threading.Condition()
        if not inline:
            threading.Thread(target=self._work, daemon=True, name="braino-brain").start()

    def ask(self, rank, work, then, name=""):
        with self._some:
            self._count += 1
            self._waiting.append((rank, self._count, name, work, then))
            self._waiting.sort(key=lambda w: w[:2])
            if self._now and rank < self._now[0][0] and (rank == 0 or self._now[0][0] > 2) and not self._now[1].is_set():
                self._now[2] = True
                self._now[1].set()
            self._some.notify_all()

    def drop(self, name="", all_of=False):
        """Forget what was asked under this name, and stop it if it runs."""
        with self._some:
            self._waiting = [w for w in self._waiting if not (all_of or w[2] == name)]
            if self._now and (all_of or self._now[0][2] == name):
                self._now[2] = False
                self._now[1].set()
            self._some.notify_all()

    @property
    def quiet(self):
        with self._some:
            return not self._waiting and not self._now

    def wait(self, seconds):
        with self._some:
            return self._some.wait_for(lambda: not self._waiting and not self._now, seconds)

    def close(self):
        self.drop(all_of=True)
        with self._some:
            self._over = True
            self._some.notify_all()

    def _next(self):
        job, stop = self._waiting.pop(0), Stop()
        self._now = [job, stop, False]      # the last: to be started again
        return job[3], job[4], stop

    def _do(self, work, then, stop):
        try:
            got = work(stop)
        except Exception:       # a mistake in there must not end the talk
            if self.inline:
                raise           # but a test is to see it
            got = None
        if not stop.is_set():
            then(got)

    def _work(self):
        while True:
            with self._some:
                self._some.wait_for(lambda: self._waiting or self._over)
                if self._over:
                    return
                job = self._next()
            self._do(*job)
            with self._some:
                job, _stop, again = self._now
                self._now = None
                if again:
                    self._waiting.append(job)
                    self._waiting.sort(key=lambda w: w[:2])
                self._some.notify_all()

    def run(self):
        while self._waiting:
            job = self._next()
            self._do(*job)
            self._now = None
