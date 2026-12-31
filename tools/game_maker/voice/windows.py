# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Windows' own voice and ear (windows.ps1), as Speaking and Hearing."""

import base64
import json
import subprocess
from pathlib import Path

import local

from . import hear, speak

SCRIPT = ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
          str(Path(__file__).resolve().parent / "windows.ps1")]


def speaking(log=lambda line: None):
    return speak.Speaking(SCRIPT + ["speak"], log)


class Hearing(hear.Hearing):
    name = "Windows"
    _proc = None

    def _open(self):
        self._proc = subprocess.Popen(SCRIPT + ["hear"], stdin=subprocess.PIPE,
                                      stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                      **local.no_window())
        local.ends_with_this_process(self._proc)

    def _ask(self, wrapped):
        self._proc.stdin.write(base64.b64encode(wrapped[0]) + b"\n")
        self._proc.stdin.flush()
        answer = self._proc.stdout.readline()
        if not answer:
            raise OSError("it ended")
        return json.loads(answer.decode("utf-8"))["text"]

    def _alive(self):
        return self._proc is not None and self._proc.poll() is None

    def _close(self):
        proc, self._proc = self._proc, None
        if proc:
            proc.kill()
            proc.wait()
            proc.stdin.close()
            proc.stdout.close()
