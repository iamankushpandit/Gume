# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Where the game maker keeps things on this computer, and how it runs them.

One code path for Windows, macOS and Linux. Everything the tool downloads
lives under .game-maker/ in the repository (gitignored), or in the folder
an installer put it in: the Python the starter or the FydeOS installer fetched, or the
Windows installer brought, the compiler, the model runtime and the model. Nothing is
installed anywhere else, and nothing here needs an administrator.
"""

import os
import platform
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
WORK = ROOT / ".game-maker"              # gitignored: everything the tool downloads or makes

# An installed copy (tools/game_maker/installer/) is the repository's files
# at one release, with no .git, a Python of its own and this file at the top,
# which the installer's build writes. It changes three things: the checks run
# without git (checks.py), a finished game is packed into a zip to upload
# rather than committed (submit.py), and setup points at the Start menu.
INSTALLED_FILE = ROOT / "game-maker-installed.json"
INSTALLED = INSTALLED_FILE.exists() and not (ROOT / ".git").exists()
RUNTIME = WORK / "runtime"
TOOLCHAIN = WORK / "toolchain"
EMSDK = TOOLCHAIN / "emsdk"
EMSDK_VERSION = "7.0.5"
IS_WINDOWS = os.name == "nt"
IS_MAC = sys.platform == "darwin"


def _first(paths):
    for p in paths:
        if p.exists():
            return p
    return None


def python_scripts():
    """Where pip put cmake and ninja for the Python this runs on."""
    base = Path(sys.executable).parent
    return base if IS_WINDOWS else base


def node():
    """emsdk's own Node, which runs the web build headless."""
    found = sorted((EMSDK / "node").glob("*/bin/node")) + sorted((EMSDK / "node").glob("*/bin/node.exe")) \
        + sorted((EMSDK / "node").glob("*/node.exe"))
    return found[-1] if found else None


def tool_env():
    """The environment every compile and run gets: emsdk's tools first, then
    the cmake and ninja pip installed beside this Python. Built afresh from
    the folders, so nothing has to be 'activated' in a shell."""
    env = dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONUTF8="1")
    paths = [EMSDK / "upstream" / "emscripten"]
    n = node()
    if n:
        paths.append(n.parent)
    exe = Path(sys.executable)
    paths += [exe.parent / "Scripts", exe.parent / "bin", exe.parent]
    env["PATH"] = os.pathsep.join(str(p) for p in paths) + os.pathsep + env.get("PATH", "")
    env["EMSDK"] = str(EMSDK)
    env["EM_CONFIG"] = str(EMSDK / ".emscripten")
    env["EMSDK_PYTHON"] = sys.executable
    env["EMSDK_NODE"] = str(n) if n else ""
    return env


def which(name):
    """A program on tool_env()'s PATH, or None."""
    import shutil
    return shutil.which(name, path=tool_env()["PATH"])


def patiently(do):
    """do(), tried again for a second while Windows says no: it lets nobody
    open or replace a file at the moment another program is replacing it."""
    until = time.monotonic() + 1
    while True:
        try:
            return do()
        except PermissionError:
            if not IS_WINDOWS or time.monotonic() > until:
                raise
            time.sleep(.01)


def write_text(path, text):
    write_bytes(path, text.encode("utf-8"))


def write_bytes(path, data):
    """A small file written whole or not at all: beside itself first, then in
    its place. A full disk or a power cut leaves the one that was there."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    part = path.with_name(path.name + ".part")
    try:
        with open(part, "wb") as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        patiently(lambda: part.replace(path))
    except OSError:
        part.unlink(missing_ok=True)
        raise


def no_window():
    if IS_WINDOWS:
        return {"creationflags": getattr(subprocess, "CREATE_NO_WINDOW", 0)}
    return {}


def console_never_pauses():
    """On Windows, stop a click in the maker's window from freezing it.

    A Windows console starts a text selection where it is clicked (Quick
    Edit), and while one is up every write to the console waits. The maker
    writes each line it logs there, so one click froze it: the model went
    on writing into a connection nobody read, and the page said nothing
    until somebody pressed Esc in a window they had no reason to look at.
    Turning Quick Edit off for this console keeps the window readable and
    takes away the freeze; Edit > Mark in the window's menu still selects."""
    if not IS_WINDOWS:
        return
    import ctypes
    from ctypes import wintypes
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel32.GetStdHandle.restype = wintypes.HANDLE
    handle = kernel32.GetStdHandle(-10)                     # STD_INPUT_HANDLE
    mode = wintypes.DWORD()
    if handle and kernel32.GetConsoleMode(wintypes.HANDLE(handle), ctypes.byref(mode)):
        # ENABLE_EXTENDED_FLAGS on, ENABLE_QUICK_EDIT_MODE off
        kernel32.SetConsoleMode(wintypes.HANDLE(handle), (mode.value | 0x80) & ~0x40)


_jobs = []      # held open for the life of this process, never closed by hand


def _job(proc, memory=0, seconds=0):
    """A Windows job object with proc in it, which ends everything in it when
    its last handle closes, and past so much memory or processor time. None
    where there is no such thing."""
    if not IS_WINDOWS:
        return None
    import ctypes
    from ctypes import wintypes

    class Basic(ctypes.Structure):
        _fields_ = [("PerProcessUserTimeLimit", ctypes.c_int64), ("PerJobUserTimeLimit", ctypes.c_int64),
                    ("LimitFlags", wintypes.DWORD), ("MinimumWorkingSetSize", ctypes.c_size_t),
                    ("MaximumWorkingSetSize", ctypes.c_size_t), ("ActiveProcessLimit", wintypes.DWORD),
                    ("Affinity", ctypes.c_size_t), ("PriorityClass", wintypes.DWORD),
                    ("SchedulingClass", wintypes.DWORD)]

    class Extended(ctypes.Structure):
        _fields_ = [("BasicLimitInformation", Basic), ("IoInfo", ctypes.c_uint64 * 6),
                    ("ProcessMemoryLimit", ctypes.c_size_t), ("JobMemoryLimit", ctypes.c_size_t),
                    ("PeakProcessMemoryUsed", ctypes.c_size_t), ("PeakJobMemoryUsed", ctypes.c_size_t)]

    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel32.CreateJobObjectW.restype = wintypes.HANDLE
    kernel32.SetInformationJobObject.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p,
                                                 wintypes.DWORD]
    kernel32.AssignProcessToJobObject.argtypes = [wintypes.HANDLE, wintypes.HANDLE]
    kernel32.CloseHandle.argtypes = [wintypes.HANDLE]
    job = kernel32.CreateJobObjectW(None, None)
    info = Extended()
    info.BasicLimitInformation.LimitFlags = 0x2000          # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    if memory:
        info.BasicLimitInformation.LimitFlags |= 0x200      # JOB_OBJECT_LIMIT_JOB_MEMORY
        info.JobMemoryLimit = memory
    if seconds:
        info.BasicLimitInformation.LimitFlags |= 0x4        # JOB_OBJECT_LIMIT_JOB_TIME
        info.BasicLimitInformation.PerJobUserTimeLimit = int(seconds * 1e7)
    if job and kernel32.SetInformationJobObject(job, 9, ctypes.byref(info), ctypes.sizeof(info)) \
            and kernel32.AssignProcessToJobObject(job, int(proc._handle)):
        return job
    if job:
        kernel32.CloseHandle(job)
    return None


def ends_with_this_process(proc):
    """On Windows, end proc when this process ends, however it ends.

    Closing start-windows.cmd's window ends the maker without a Ctrl+C, so
    nothing it would run on the way out runs, and a model server started
    with no window of its own would go on holding its 5 GB of memory with
    nothing left to stop it. Windows closes the job's handle as this process
    ends, and that ends the server. Elsewhere the maker's own stop() is the
    answer it always was."""
    job = _job(proc)
    if job:
        _jobs.append(job)


def limited(proc, memory, seconds):
    """Hold proc, and what it starts, to so much memory and processor time on
    Windows; elsewhere the shell that starts it does (walls.run). What it
    returns goes to end_all()."""
    job = _job(proc, memory, seconds)
    if IS_WINDOWS and not job and proc.poll() is None:
        proc.kill()
        proc.wait()
        raise OSError("a limit could not be set on a program")
    return job


def end_all(proc, job):
    """End proc and everything it started, if anything of it still runs."""
    if job:
        import ctypes
        from ctypes import wintypes
        close = ctypes.WinDLL("kernel32").CloseHandle
        close.argtypes = [wintypes.HANDLE]
        close(job)
    elif not IS_WINDOWS:
        import signal
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except (ProcessLookupError, PermissionError):
            pass
    if proc.poll() is None:
        proc.kill()
    proc.wait()


class Cancelled(BaseException):
    """The person pressed Stop. It is raised by whatever the work reports to,
    and is no Exception, so nothing on the way takes it for a fault."""


def run(argv, log, timeout=None, cwd=None, env=None, quiet=False):
    """A command, its output streamed to log() a line at a time.
    Returns (exit code, all output)."""
    argv = [str(a) for a in argv]
    if not quiet:
        log("$ %s" % " ".join(argv))
    exe = which(argv[0]) or argv[0]
    try:
        proc = subprocess.Popen([exe] + argv[1:], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                stdin=subprocess.DEVNULL, text=True, encoding="utf-8",
                                errors="replace", bufsize=1, cwd=str(cwd or ROOT),
                                env=env or tool_env(), **no_window())
    except FileNotFoundError:
        log("not found: %s" % argv[0])
        return 127, ""
    lines = []
    start = time.time()
    try:
        for line in proc.stdout:
            line = line.rstrip("\r\n")
            lines.append(line)
            if not quiet:
                log(line)
            if timeout and time.time() - start > timeout:
                proc.kill()
                lines.append("(stopped after %d s)" % timeout)
                break
    except Cancelled:
        proc.kill()
        proc.wait()
        raise
    return proc.wait(), "\n".join(lines)


def run_tool(script, args, log, timeout=None):
    """One of the repository's own tools/*.py, on this Python."""
    return run([sys.executable, str(ROOT / "tools" / script)] + list(args), log, timeout=timeout)


def machine():
    """What the maker's computer has: for choosing a model, and for the page."""
    ram_gb = None
    try:
        if IS_WINDOWS:
            import ctypes

            class MEMORYSTATUSEX(ctypes.Structure):
                _fields_ = [("dwLength", ctypes.c_ulong), ("dwMemoryLoad", ctypes.c_ulong),
                            ("ullTotalPhys", ctypes.c_ulonglong), ("ullAvailPhys", ctypes.c_ulonglong),
                            ("ullTotalPageFile", ctypes.c_ulonglong), ("ullAvailPageFile", ctypes.c_ulonglong),
                            ("ullTotalVirtual", ctypes.c_ulonglong), ("ullAvailVirtual", ctypes.c_ulonglong),
                            ("sullAvailExtendedVirtual", ctypes.c_ulonglong)]
            stat = MEMORYSTATUSEX()
            stat.dwLength = ctypes.sizeof(MEMORYSTATUSEX)
            ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(stat))
            ram_gb = stat.ullTotalPhys / 2 ** 30
        elif IS_MAC:
            out = subprocess.run(["sysctl", "-n", "hw.memsize"], capture_output=True, text=True)
            ram_gb = int(out.stdout.strip()) / 2 ** 30
        else:
            with open("/proc/meminfo") as f:
                for line in f:
                    if line.startswith("MemTotal:"):
                        ram_gb = int(line.split()[1]) / 2 ** 20
                        break
    except Exception:
        ram_gb = None
    return {"ram_gb": round(ram_gb, 1) if ram_gb else None,
            "cpus": os.cpu_count(),
            "system": "%s %s %s" % (platform.system(), platform.release(), platform.machine())}
