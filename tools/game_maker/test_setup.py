# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for setup.py's first start: python tools/game_maker/test_setup.py

The downloads come from a server on 127.0.0.1 that this test starts; nothing
goes to the internet.
"""

import hashlib
import os
import sys
import tempfile
import threading
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import setup  # noqa: E402

DATA = os.urandom(3 << 20)
SHA = hashlib.sha256(DATA).hexdigest()


class Quiet(SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


def serve(folder):
    server = ThreadingHTTPServer(("127.0.0.1", 0), partial(Quiet, directory=str(folder)))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server, "http://127.0.0.1:%d/" % server.server_address[1]


def quietly(fn):
    """Run fn with setup's lines and progress collected rather than printed."""
    lines, reports = [], []
    setup._out["log"], setup._out["progress"] = lines.append, reports.append
    try:
        return fn(), lines, reports
    finally:
        setup._out["log"], setup._out["progress"] = None, None


def test_download_reports_progress_and_is_checked():
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "srv").mkdir()
        (tmp / "srv" / "thing.bin").write_bytes(DATA)
        server, url = serve(tmp / "srv")
        try:
            dest = tmp / "out" / "thing.bin"
            got, lines, reports = quietly(lambda: setup.fetch(url + "thing.bin", dest, len(DATA), SHA))
            assert got == dest and dest.read_bytes() == DATA
            assert not dest.with_name("thing.bin.part").exists()
            assert reports and reports[-1]["got"] == reports[-1]["total"] == len(DATA)
            assert all(r["file"] == "thing.bin" for r in reports)
            assert any("checked: sha256" in line for line in lines)
        finally:
            server.shutdown()


def test_a_wrong_file_stops_setup_and_is_deleted():
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "srv").mkdir()
        (tmp / "srv" / "thing.bin").write_bytes(DATA)
        server, url = serve(tmp / "srv")
        try:
            dest = tmp / "out" / "thing.bin"
            try:
                quietly(lambda: setup.fetch(url + "thing.bin", dest, len(DATA), "0" * 64))
                raise AssertionError("a file with the wrong checksum was accepted")
            except setup.Stopped as e:
                assert "not the file that was published" in str(e)
            assert not dest.exists() and not dest.with_name("thing.bin.part").exists()
        finally:
            server.shutdown()


def test_a_busy_site_is_waited_for_and_then_said():
    asked, waited, answers = [], [], []

    class Busy(Quiet):
        def do_GET(self):
            asked.append(self.path)
            code, headers = answers.pop(0) if answers else (200, {})
            self.send_response(code)
            for k, v in headers.items():
                self.send_header(k, v)
            self.send_header("Content-Length", str(len(DATA) if code == 200 else 0))
            self.end_headers()
            if code == 200:
                self.wfile.write(DATA)

    server = ThreadingHTTPServer(("127.0.0.1", 0), Busy)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    url, real = "http://127.0.0.1:%d/thing.bin" % server.server_address[1], setup.time.sleep
    setup.time.sleep = waited.append
    try:
        with tempfile.TemporaryDirectory() as tmp:
            dest, told = Path(tmp) / "thing.bin", []
            answers[:] = [(429, {"Retry-After": "7"}), (429, {"RateLimit": '"resolvers";r=0;t=42'}), (503, {})]
            quietly(lambda: setup.fetch(url, dest, len(DATA), SHA, told.append))
            assert dest.read_bytes() == DATA and len(asked) == 4
            assert waited == [7, 42, 180], waited
            assert len(told) == 3 and "asked again in 7 seconds" in told[0], told
            for given, times in (([(429, {})] * 9, 4), ([(429, {"Retry-After": "4000"})], 1), ([(404, {})], 1)):
                asked.clear()
                answers[:] = given
                try:
                    quietly(lambda: setup.fetch(url, Path(tmp) / "other.bin", len(DATA), SHA))
                    raise AssertionError("it went on")
                except setup.Stopped as e:
                    assert ("turned this download away" in str(e)) == (given[0][0] == 429), e
                assert len(asked) == times, (given[0], len(asked))
    finally:
        setup.time.sleep = real
        server.shutdown()


def test_run_reports_each_step_and_says_why_it_stopped():
    calls = []
    real_steps, real_status = setup._steps, setup.status
    setup.status = lambda key=None: {"room": True}
    try:
        setup._steps = lambda key: [("One", lambda: calls.append(1)),
                                    ("Two", lambda: setup.fail("no network"))]
        lines, reports = [], []
        res = setup.run("default", lines.append, reports.append)
        assert res == {"ok": False, "step": "ready", "why": "no network"}, res
        assert calls == [1]
        assert [r["step"] for r in reports if "title" in r] == [1, 2]
        assert any("SETUP STOPPED: no network" in line for line in lines)
        assert setup._out["log"] is None and setup._out["progress"] is None
        setup._steps = lambda key: [("One", lambda: None)]
        assert setup.run("default", lines.append)["ok"]
    finally:
        setup._steps, setup.status = real_steps, real_status


def test_status_says_what_and_from_where():
    s = setup.status("small")
    assert set(s) >= {"ready", "todo", "total_size", "free_size", "room", "model"}
    for t in s["todo"]:
        assert t["what"] and t["from"] and t["bytes"] > 0 and t["size"]
    assert s["ready"] == (not s["todo"])


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name)
