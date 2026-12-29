# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Runs the card updater for real, on made-up cards.

    python tools/pi_update_test.py            # on Windows: it runs PowerShell 5.1

host/card-update/Update-Braino-Card.cmd is the file people double-click in
Windows. It writes a release over a card that has players on it, a Raspberry
Pi's or an RG40XX V's. A mistake in it could erase them, so this test makes small card images
laid out as host/rpizero2w/board/genimage.cfg lays a card out, packs updates
from them with the real tools/pack_pi_update.py, and runs the updater on them
as Windows runs a file that is double-clicked:

  - an update for each board, one card FAT16 and one FAT32: the boot and
    system partitions become the update's, and every other byte of the card
    -- the partition table, the gaps, BRAINODATA -- stays what it was;
  - the same update again, and one over a card pulled out half-way;
  - every refusal it can make about an update or a card, each with its own
    words, exit code 1, and not one byte of the card changed;
  - a card that does not hold what was written, and a players' partition that
    changed meanwhile: the script must say so. A copy of the script with one
    line added spoils the byte, between its writing and its reading back;
  - the list of cards, with the answers typed for it: only Braino's cards
    have a number, the card chosen is the one written, and a wrong number,
    "no" or nobody there writes nothing. A card with another Linux for the
    RG40XX V has none, though its files have the same names;
  - a download that fails: it says so, uses the update beside it, and names
    the version before it asks;
  - the computer's own disks: never listed, and refused when named, though
    they hold every file of a Braino card. What Windows says of the computer
    the test runs on is read too, and its own disk must not be among the
    cards;
  - administrator rights: the file starts itself again when it has none, and
    that second start keeps its folder, its update and its disk; refused, no
    Raspberry Pi card can be chosen;
  - folders and file names Windows itself makes, "(1)" and spaces included.

IT NEVER TOUCHES A REAL DISK. Every run is given a file or a folder this test
made: as -CardImage, or in the list of made-up drives -PretendDrives names,
which the updater shows in place of the real ones; start() refuses any other
run. So what needs a person or a card in a reader is not tested here: the
warnings Windows shows for a downloaded file, its question about
administrator rights, downloading the update, and locking the card's drive
letter.

card-update.yml runs this on Windows for every pull request and every
release, and nothing is published unless it passes
(tools/check_release_gate.py).

--script tests another copy of the updater, --jobs says how many cards at
once, and words after the options run only the cases with them in the name.
"""

import argparse
import hashlib
import json
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import zipfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPT = os.path.join(ROOT, "host", "card-update", "Update-Braino-Card.cmd")
PACKER = os.path.join(ROOT, "tools", "pack_pi_update.py")
MIB = 1 << 20
KERNEL = {"rpizero2w": b"IMAGE      ", "rpizerow": b"ZIMAGE     "}
OTHER = {"rpizero2w": "rpizerow", "rpizerow": "rpizero2w"}

# A card in small. The boot partition starts where a real one does; neither
# size is a whole number of the script's 4 MiB pieces, so the short last
# piece is written too.
BOOT_AT, BOOT, SYSTEM, DATA = 4 * MIB, 6 * MIB, 10 * MIB, 3 * MIB


# Where the updater has written the card and not yet read it back.
READ_BACK = "    # 5. Read it all back"


def noise(size, seed):
    return bytearray(random.Random(seed).randbytes(size))


def fat(size, board, seed, fat32=False, label=b"BRAINO     ", kernel=True,
        firmware=(b"BOOTCODEBIN", b"START   ELF")):
    """A FAT partition with a volume label and a root directory. Only what
    tells one card from another is real; the rest is noise, so a byte that
    is written wrongly or not at all shows."""
    part = noise(size, seed)
    entries = [(label, 0x08), (b"\xe5LD     TXT", 0x20), (b"CONFIG  TXT", 0x20)]
    entries += [(name, 0x20) for name in firmware]
    if kernel:
        entries.append((KERNEL[board], 0x20))
    root = b"".join(name + bytes([kind]) + bytes(20) for name, kind in entries)
    head = bytearray(512)
    sectors = size // 512
    per_cluster, reserved, fats, fat_size = 1, 32, 2, 100
    if fat32:
        struct.pack_into("<HBHBHHBH", head, 11, 512, per_cluster, reserved, fats, 0, 0, 0xF8, 0)
        struct.pack_into("<II", head, 32, sectors, fat_size)
        struct.pack_into("<I", head, 44, 2)
        # The root directory in two clusters that are not neighbours.
        first_data = reserved + fats * fat_size
        table = bytearray(fat_size * 512)
        struct.pack_into("<I", table, 2 * 4, 9)
        struct.pack_into("<I", table, 9 * 4, 0x0FFFFFFF)
        for i in range(fats):
            at = (reserved + i * fat_size) * 512
            part[at:at + len(table)] = table
        # A cluster holds 16 entries: fill the first with deleted ones.
        root = root[:32] + (b"\xe5" + bytes(31)) * 15 + root[32:]
        root = root.ljust(1024, b"\0")
        for cluster, piece in ((2, root[:512]), (9, root[512:])):
            at = (first_data + cluster - 2) * 512
            part[at:at + 512] = piece
    else:
        struct.pack_into("<HBHBHHBH", head, 11, 512, per_cluster, reserved, fats, 512, sectors, 0xF8, fat_size)
        at = (reserved + fats * fat_size) * 512
        part[at:at + 512 * 32] = root.ljust(512 * 32, b"\0")
    head[510:512] = b"\x55\xaa"
    part[0:512] = head
    return part


def ext4(size, label, seed):
    """Noise with an ext4 superblock's magic and label, which is all the
    script and the packer read of one."""
    part = noise(size, seed)
    part[1024 + 0x38:1024 + 0x3A] = b"\x53\xef"
    part[1024 + 0x78:1024 + 0x88] = label.ljust(16, b"\0")
    return part


def card(board="rpizero2w", tag="old", types=(0x0C, 0x83, 0x83), boot_at=BOOT_AT,
         boot=BOOT, gap=0, system=SYSTEM, data_gap=0, data=DATA, tail=0,
         system_label=b"BRAINOSYS", data_label=b"BRAINODATA", **boot_options):
    """A card image. `tag` seeds what is on it: "old" and "new" differ in
    every partition."""
    system_at = boot_at + boot + gap
    data_at = system_at + system + data_gap
    image = noise(data_at + data + tail, tag + "card")
    image[0:512] = bytes(512)
    spans = ((boot_at, boot), (system_at, system), (data_at, data))
    for i, (kind, (start, length)) in enumerate(zip(types, spans)):
        struct.pack_into("<B3xB3xII", image, 446 + 16 * i, 0x80 if i == 0 else 0,
                         kind, start // 512, length // 512)
    image[510:512] = b"\x55\xaa"
    image[boot_at:boot_at + boot] = fat(boot, board, tag + "boot", **boot_options)
    image[system_at:system_at + system] = ext4(system, system_label, tag + "system")
    image[data_at:data_at + data] = ext4(data, data_label, tag + "data")
    return image


# What tells a card apart on the drive Windows shows of it.
PI_FILE = {"rpizero2w": "bcm2710-rpi-zero-2-w.dtb", "rpizerow": "bcm2708-rpi-zero-w.dtb"}
HANDHELD_FILES = ("Image", "sun50i-h700-anbernic-rg40xx-v.dtb",
                  "sun50i-h700-anbernic-rg40xx-v-v2-panel.dtb", "extlinux/extlinux.conf")


def folder_files(root):
    found = {}
    for folder, _, names in os.walk(root):
        for name in names:
            path = os.path.join(folder, name)
            with open(path, "rb") as handle:
                found[os.path.relpath(path, root).replace(os.sep, "/")] = handle.read()
    return found


def part_between(text, start, end):
    """The lines of the updater from one of its comments to another."""
    if text.count(start) != 1 or text.count(end) != 1:
        return None
    return text[text.index(start):text.index(end)]


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Test:
    def __init__(self, folder, script, jobs, only):
        self.folder = os.path.realpath(folder)
        self.script = script
        self.only = only
        self.ran = 0
        self.failures = []
        self.pool = ThreadPoolExecutor(jobs)
        self.free = threading.Semaphore(jobs)
        self.waiting = []
        self.disks = 100
        self.count = threading.Lock()

    def new_folder(self):
        return tempfile.mkdtemp(dir=self.folder)

    def start(self, case, name, *args):
        """Runs a case beside the others, once there is room for it: a card
        is 20 MB, and is let go of when its case is done."""
        if self.only and self.only not in name:
            return
        self.ran += 1
        self.free.acquire()

        def run():
            try:
                self.judge(name, *case(*args))
            finally:
                self.free.release()
        self.waiting.append(self.pool.submit(run))

    def finish(self):
        for one in self.waiting:
            one.result()

    def packed(self, image, board):
        """The update tools/pack_pi_update.py makes of a card image."""
        folder = self.new_folder()
        with open(os.path.join(folder, "braino-%s.img" % board), "wb") as handle:
            handle.write(image)
        subprocess.run([sys.executable, PACKER, folder, board], check=True,
                       stdout=subprocess.DEVNULL)
        return os.path.join(folder, "braino-%s-update.zip" % board)

    def altered(self, update, change=None, add=None, lines=None):
        """A copy of an update with a part, a further file or lines of its
        list changed, and a .sha256 that matches the copy: what is wrong is
        inside, where the outer checksum cannot see it."""
        with zipfile.ZipFile(update) as archive:
            parts = {name: archive.read(name) for name in archive.namelist()}
        parts.update(change or {})
        parts.update(add or {})
        if lines:
            listed = dict(line.split("=", 1) for line in
                          parts["braino-update.txt"].decode().splitlines())
            listed.update(lines)
            parts["braino-update.txt"] = "".join(
                "%s=%s\n" % kv for kv in listed.items() if kv[1] is not None).encode()
        out = os.path.join(self.new_folder(), os.path.basename(update))
        with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=1) as archive:
            for name, content in parts.items():
                archive.writestr(name, content)
        with open(out, "rb") as handle:
            self.checksum(out, sha(handle.read()))
        return out

    @staticmethod
    def checksum(update, digest, name=None):
        with open(update[:-4] + ".sha256", "w", encoding="ascii", newline="\n") as handle:
            handle.write("%s  %s\n" % (digest, name or os.path.basename(update)))

    def notices(self, name, update, image, release, at, words):
        self.start(self.noticed, name, update, image, release, at, words)

    def noticed(self, update, image, release, at, words):
        """The byte at `at` is spoiled once the script has written the card,
        and before it reads it back."""
        with open(self.script, encoding="utf-8") as handle:
            text = handle.read()
        if text.count(READ_BACK) != 1:
            return ["the updater has no '%s' to spoil the card before" % READ_BACK.strip()], ""
        end = BOOT_AT + BOOT + SYSTEM
        expected = bytearray(image)
        expected[BOOT_AT:end] = release[BOOT_AT:end]
        expected[at] ^= 1
        spoil = ("    $f = [IO.File]::Open($script:dev, 'Open', 'ReadWrite', 'ReadWrite'); "
                 "$f.Position = %d; $f.WriteByte(%d); $f.Close()\n" % (at, expected[at]))
        script = os.path.join(self.new_folder(), os.path.basename(SCRIPT))
        with open(script, "w", encoding="utf-8", newline="\r\n") as handle:
            handle.write(text.replace(READ_BACK, spoil + READ_BACK))
        code, printed, after = self.run(update, image, script)
        wrong = []
        if after != expected:
            wrong.append("the card is not the update with that one byte spoiled")
        if code != 1:
            wrong.append("exit code %d, expected 1" % code)
        if "".join(words.split()) not in "".join(printed.split()):
            wrong.append('it did not say "%s"' % words)
        return wrong, printed

    @staticmethod
    def begin(script, options, answers):
        """Starts the updater as Windows starts a file that is
        double-clicked -- cmd, and the file's name in two pairs of quotes --
        and answers it. Never without a made-up card: a run with neither
        option would go on to the real ones."""
        if options[0] not in ("-CardImage", "-PretendDrives"):
            sys.exit("pi_update_test: a run without a made-up card")
        # PowerShell 7's module folders, handed on, stop 5.1 finding its own.
        env = {k: v for k, v in os.environ.items() if k.upper() != "PSMODULEPATH"}
        line = 'cmd.exe /d /c ""%s"%s"' % (script, "".join(' "%s"' % o for o in options))
        done = subprocess.run(line, input="".join(a + "\n" for a in answers).encode(),
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env,
                              timeout=300)
        return done.returncode, done.stdout.decode("utf-8", "replace")

    def run(self, update, image, script=None):
        """(exit code, what it printed, the card afterwards)"""
        path = os.path.join(self.new_folder(), "card.img")
        with open(path, "wb") as handle:
            handle.write(image)
        # Only ever a file this test made; see the note at the top.
        if not os.path.isfile(path) or not os.path.realpath(path).startswith(self.folder + os.sep):
            sys.exit("pi_update_test: %s is not a file this test made" % path)
        code, printed = self.begin(script or self.script,
                                   ["-CardImage", path, "-Update", update], [])
        with open(path, "rb") as handle:
            after = handle.read()
        os.remove(path)
        return code, printed, after

    def pretend(self, updates, drives, answers, options=(), rights="asks",
                place=("Down loads & more", "Update-Braino-Card (1).cmd"), download="works"):
        """Runs the updater with a list of made-up drives and the answers
        typed for it: (exit code, what it printed). The updates lie beside
        it, as they do once it has downloaded them, in a folder and under a
        name Windows makes: a second download is called "(1)"."""
        folder = os.path.join(self.new_folder(), place[0])
        os.mkdir(folder)
        script = shutil.copy(self.script, os.path.join(folder, place[1]))
        for update in updates:
            shutil.copy(update, folder)
            if os.path.exists(update[:-4] + ".sha256"):
                shutil.copy(update[:-4] + ".sha256", folder)
        for drive in drives:
            for path in drive["Roots"] + [drive.get("Image", self.folder + os.sep)]:
                if not os.path.realpath(path).startswith(self.folder):
                    sys.exit("pi_update_test: %s is not something this test made" % path)
        listed = os.path.join(folder, "drives.json")
        with open(listed, "w", encoding="ascii") as handle:
            json.dump({"Rights": rights, "Download": download, "Drives": drives}, handle)
        return self.begin(script, ["-PretendDrives", listed] + list(options), answers)

    def drive(self, name, files, image=None, size=32 * 10 ** 9, disk=None, **windows):
        """A made-up drive: a folder with the files that tell what it is, and
        for a Raspberry Pi card the card image that is written."""
        root = self.new_folder()
        for path, content in files.items():
            path = os.path.join(root, *path.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as handle:
                handle.write(content)
        with self.count:
            self.disks += 1
            number = self.disks
        made = {"Disk": disk or number, "Name": name, "Size": size, "Bus": "USB",
                "Removable": True, "Own": False, "Roots": [root], "Label": "BRAINO"}
        made.update(windows)
        if image is not None:
            made["Image"] = os.path.join(self.new_folder(), "card.img")
            with open(made["Image"], "wb") as handle:
                handle.write(image)
        return made

    def chooses(self, name, *args, **how):
        self.start(lambda: self.chosen(*args, **how), name)

    def chosen(self, updates, cards, answers, code, words, others=(), never=(), **how):
        """`cards` is [(board, image, what it must hold afterwards)]."""
        drives = list(others)
        for board, image, _ in cards:
            drives.append(self.drive("Reader", {PI_FILE[board]: b"x"}, image))
        got, printed = self.pretend(updates, drives, answers, **how)
        wrong = [] if got == code else ["exit code %d, expected %d" % (got, code)]
        for (board, _, after), made in zip(cards, drives[len(others):]):
            with open(made["Image"], "rb") as handle:
                if handle.read() != after:
                    wrong.append("the %s card is not what it should be" % board)
        flat = "".join(printed.split())
        wrong += ['it did not say "%s"' % w for w in words if "".join(w.split()) not in flat]
        wrong += ['it said "%s"' % w for w in never if "".join(w.split()) in flat]
        return wrong, printed

    def handheld(self, name, *args, **how):
        self.start(lambda: self.handheld_chosen(*args, **how), name)

    def handheld_chosen(self, update, drives, answers, code, words, updated, **how):
        """An RG40XX V's card. `updated` is the place in `drives` of the
        card that must hold the update, or None."""
        before = [folder_files(d["Roots"][0]) for d in drives]
        got, printed = self.pretend([update], drives, answers, **how)
        wrong = [] if got == code else ["exit code %d, expected %d" % (got, code)]
        for i, d in enumerate(drives):
            expected = dict(before[i])
            if i == updated:
                with zipfile.ZipFile(update) as archive:
                    expected.update((n, archive.read(n)) for n in archive.namelist()
                                    if n != "braino-update.txt")
            if folder_files(d["Roots"][0]) != expected:
                wrong.append("drive %d is not what it should be" % (i + 1))
        flat = "".join(printed.split())
        wrong += ['it did not say "%s"' % w for w in words if "".join(w.split()) not in flat]
        return wrong, printed

    def judge(self, name, wrong, printed):
        lines = ["%s  %s" % ("FAIL" if wrong else "ok  ", name)]
        if wrong:
            self.failures.append(name)
            lines += ["        " + line for line in wrong] + ["      it printed:"]
            lines += ["        | " + line for line in printed.strip().splitlines()]
        print("\n".join(lines) + "\n", end="", flush=True)

    def updates(self, name, update, image, release):
        self.start(self.updated, name, update, image, release)

    def refuses(self, name, update, image, words):
        self.start(self.refused, name, update, image, words)

    def updated(self, update, image, release):
        """The update must be written: `release` is the image it was packed
        from, laid out as the card is."""
        code, printed, after = self.run(update, image)
        end = BOOT_AT + BOOT + SYSTEM
        wrong = []
        if code != 0:
            wrong.append("exit code %d, expected 0" % code)
        if len(after) != len(image):
            wrong.append("the card is %d bytes, and was %d" % (len(after), len(image)))
        if after[:BOOT_AT] != image[:BOOT_AT]:
            wrong.append("the bytes before BRAINO changed: the partition table is there")
        if after[BOOT_AT:BOOT_AT + BOOT] != release[BOOT_AT:BOOT_AT + BOOT]:
            wrong.append("BRAINO is not the update's")
        if after[BOOT_AT + BOOT:end] != release[BOOT_AT + BOOT:end]:
            wrong.append("BRAINOSYS is not the update's")
        if after[end:] != image[end:]:
            wrong.append("THE PLAYERS' PARTITION CHANGED, or what follows it")
        return wrong, printed

    def refused(self, update, image, words):
        code, printed, after = self.run(update, image)
        wrong = []
        if code != 1:
            wrong.append("exit code %d, expected 1" % code)
        # Compared without spaces: PowerShell folds long lines.
        if "".join(words.split()) not in "".join(printed.split()):
            wrong.append('it did not say "%s"' % words)
        if after != image:
            wrong.append("THE CARD WAS WRITTEN")
        return wrong, printed


def cases(t):
    old, new = card(), card(tag="new")
    update = t.packed(new, "rpizero2w")
    new32 = card("rpizerow", "new", fat32=True)
    update32 = t.packed(new32, "rpizerow")

    # What it is for. The card's BRAINODATA is bigger than the release's, and
    # there is more card after it.
    t.updates("Zero 2 W: updated, the players' partition the same",
              update, card(data=DATA + 2 * MIB, tail=MIB), new)
    t.updates("Zero W: updated, the players' partition the same",
              update32, card("rpizerow", data=DATA + 2 * MIB, tail=MIB, fat32=True), new32)
    done = bytes(new[:BOOT_AT + BOOT + SYSTEM]) + bytes(old[BOOT_AT + BOOT + SYSTEM:])
    done = bytes(old[:BOOT_AT]) + done[BOOT_AT:]
    t.updates("the same update again", update, done, new)
    half = bytearray(old)
    half[BOOT_AT + BOOT:BOOT_AT + BOOT + 4 * MIB] = new[BOOT_AT + BOOT:BOOT_AT + BOOT + 4 * MIB]
    t.updates("a card pulled out half-way, updated again", update, half, new)

    # A card that fails, and a players' partition something else wrote to.
    held = "The card does not hold what was written to "
    t.notices("a system that does not read back", update, old, new, BOOT_AT + BOOT + SYSTEM - 1,
              held + "the system (BRAINOSYS).")
    t.notices("a boot partition that does not read back", update, old, new, BOOT_AT + BOOT - 1,
              held + "the boot partition (BRAINO).")
    t.notices("a players' partition that changed meanwhile", update, old, new, len(old) - 1,
              "BRAINODATA changed while the card was being updated.")

    # The update.
    with open(update, "rb") as handle:
        packed = handle.read()

    def copy(content=packed):
        out = os.path.join(t.new_folder(), os.path.basename(update))
        with open(out, "wb") as handle:
            handle.write(content)
        return out
    bare = copy()
    t.refuses("no .sha256 file", bare, old, "No braino-rpizero2w-update.sha256 beside the update")
    named = copy()
    t.checksum(named, sha(packed), "braino-rpizerow-update.zip")
    t.refuses("a .sha256 for another file", named, old, "has no checksum for braino-rpizero2w-update.zip")
    wrong = copy()
    t.checksum(wrong, sha(b"another update"))
    t.refuses("a wrong checksum", wrong, old, "Download it again.")
    broken = bytearray(packed)
    broken[len(broken) // 2] ^= 1
    damaged = copy(broken)
    t.checksum(damaged, sha(packed))
    t.refuses("an update damaged on the way", damaged, old, "and its .sha256 file says")
    t.refuses("something more in the update", t.altered(update, add={"data.ext4": b"players"}), old,
              "This is not a Braino Pi update. Expected:")
    for key in ("board", "version", "boot_offset", "boot_size", "boot_sha256", "system_offset",
                "system_size", "system_sha256", "data_offset"):
        t.refuses("a list without %s" % key, t.altered(update, lines={key: None}), old,
                  "braino-update.txt has no %s." % key)
    t.refuses("a list for an unknown board", t.altered(update, lines={"board": "rg40xxv"}), old,
              "which is not a Raspberry Pi Zero.")
    for part, key in (("boot.vfat", "boot"), ("rootfs.ext4", "system")):
        t.refuses("%s shorter than its list says" % part,
                  t.altered(update, change={part: bytes(MIB)}), old, "and its list says")
        t.refuses("%s not the one its list names" % part,
                  t.altered(update, lines={key + "_sha256": sha(b"")}), old,
                  "This update is damaged: %s does not match its list." % part)

    # The other board's.
    t.refuses("the Zero W's update on a Zero 2 W's card", update32, old,
              "This card is a Raspberry Pi Zero 2 W's, and the update is for the Raspberry Pi Zero W / WH.")
    t.refuses("the Zero 2 W's update on a Zero W's card", update, card("rpizerow", fat32=True),
              "This card is a Raspberry Pi Zero W / WH's, and the update is for the Raspberry Pi Zero 2 W.")

    # A card laid out another way. Each moves one thing and keeps the rest
    # where the update has it, so each comparison is what refuses its own.
    laid = "lays the card out differently"
    t.refuses("BRAINO starts elsewhere", update,
              card(boot_at=BOOT_AT + MIB, boot=BOOT, gap=-MIB), laid)
    t.refuses("BRAINO is smaller", update, card(boot=BOOT - MIB, gap=MIB), laid)
    t.refuses("BRAINOSYS starts elsewhere", update, card(gap=MIB, data_gap=-MIB), laid)
    t.refuses("BRAINOSYS is smaller", update, card(system=SYSTEM - MIB, data_gap=MIB), laid)
    t.refuses("BRAINODATA starts elsewhere", update, card(data_gap=MIB),
              "puts BRAINODATA somewhere else")
    # A card and an update that agree with each other, on a system partition
    # running into the players'. The packer makes no such update.
    into = card(data_gap=-MIB)
    t.refuses("a system that would reach BRAINODATA",
              t.altered(update, lines={"data_offset": str(BOOT_AT + BOOT + SYSTEM - MIB)}), into,
              "Refusing: rootfs.ext4 would reach BRAINODATA.")

    # Not a Braino Pi card.
    blank = bytearray(old)
    blank[510:512] = b"\0\0"
    t.refuses("no partition table", update, blank, "it has no partition table")
    t.refuses("two partitions, as the RG40XX V's card has", update, card(types=(0x0C, 0x83)),
              "this one has 2 (0C,83)")
    t.refuses("three partitions of other kinds", update, card(types=(0x0C, 0x83, 0x07)),
              "this one has 3 (0C,83,07)")
    unformatted = bytearray(old)
    unformatted[BOOT_AT:BOOT_AT + 512] = bytes(512)
    t.refuses("a first partition that is not FAT", update, unformatted, "its first partition is not FAT")
    not_braino = "not BRAINO with the Raspberry Pi firmware on it"
    t.refuses("a first partition with another name", update, card(label=b"BOOT       "), not_braino)
    t.refuses("BRAINO without START.ELF", update, card(firmware=(b"BOOTCODEBIN",)), not_braino)
    t.refuses("BRAINO without BOOTCODE.BIN", update, card(firmware=(b"START   ELF",)), not_braino)
    t.refuses("BRAINO without a kernel", update, card(kernel=False), "there is no Raspberry Pi kernel")
    t.refuses("another system partition", update, card(system_label=b"rootfs"),
              "are 'rootfs' and 'BRAINODATA'")
    t.refuses("another third partition", update, card(data_label=b"photos"),
              "are 'BRAINOSYS' and 'photos'")
    raw = bytearray(old)
    raw[BOOT_AT + BOOT + SYSTEM + 1024 + 0x38] = 0
    t.refuses("a third partition that is not ext4", update, raw, "and '(not ext4)'")


def lists(t):
    """Choosing the card: starting the file, the rights and the list."""
    old, new = card(), card(tag="new")
    old32, new32 = card("rpizerow", fat32=True), card("rpizerow", "new", fat32=True)
    both = [t.packed(new, "rpizero2w"), t.packed(new32, "rpizerow")]
    end = BOOT_AT + BOOT + SYSTEM
    with zipfile.ZipFile(both[0]) as archive:
        version = dict(line.split("=", 1) for line in
                       archive.read("braino-update.txt").decode().splitlines())["version"]

    def with_players(image, release):
        return bytes(image[:BOOT_AT]) + bytes(release[BOOT_AT:end]) + bytes(image[end:])
    handheld = t.drive("Handheld card", {f: b"old " + f.encode() for f in HANDHELD_FILES})
    stick = t.drive("Photos", {"holiday.jpg": b"a picture"}, size=64 * 10 ** 9)
    others = (handheld, stick)
    zero2 = ("rpizero2w", old, with_players(old, new))
    zero = ("rpizerow", old32, with_players(old32, new32))

    def same(one):
        return (one[0], one[1], bytes(one[1]))
    every = ["Handheld card", "Braino, Anbernic RG40XX V", "Photos", "not a Braino card"]
    # With the RG40XX V's card first in the list, a Raspberry Pi's is 2.
    t.chooses("the list: one card, chosen and updated", both, [zero2], ["2", "y"], 0,
              every + ["press Yes", "Braino, Raspberry Pi Zero 2 W", "Put Braino", "unchanged", "Done:",
                       "Press Enter to close this window"], others)
    t.chooses("the list: the second of two Pi cards, with its own board's update", both,
              [same(zero2), zero], ["3", "Y"], 0, ["Braino, Raspberry Pi Zero W / WH", "Done:"], others)
    t.chooses("the list: wrong answers, then the right one", both, [zero2],
              ["", "0", "3", "one", " 2 ", "yes"], 0,
              ["There is no card with the number '3'.", "There is no card with the number 'one'."], others)
    t.chooses("the list: no at the end", both, [same(zero2)], ["1", "n"], 1, ["Nothing written."])
    t.chooses("the list: Enter at the end is not yes", both, [same(zero2)], ["1", ""], 1, ["Nothing written."])
    t.chooses("the list: Q", both, [same(zero2)], ["q"], 1, ["Nothing written."])
    t.chooses("the list: nobody there", both, [same(zero2)], [], 1, ["Nothing written."])
    t.chooses("the list: nobody there for the last question", both, [same(zero2)], ["1"], 1, ["Nothing written."])
    t.chooses("the list: no Braino Pi card in the PC", both, [], ["", "q"], 1,
              ["Photos", "not a Braino card", "None of them is a card that can be updated.",
               "Nothing written.", "Press Enter to close this window"], [stick])
    t.chooses("the list: nothing plugged in", both, [], ["q"], 1, ["None.", "Nothing written."])
    # It looks like the board's on the drive, and is not a card laid out so.
    t.chooses("the list: a card that only looks right", both,
              [("rpizero2w", blank_table(old), bytes(blank_table(old)))], ["1", "y"], 1,
              ["it has no partition table"])

    # The computer's own disks, each with everything a Braino card has on it.
    # One reason each: Windows is on it, or it is built in.
    def own(name, **windows):
        return t.drive(name, {PI_FILE["rpizero2w"]: b"x", **{f: b"x" for f in HANDHELD_FILES}},
                       old, **windows)
    mine = [own("The disk with Windows", disk=7, Own=True),
            own("A disk built in", disk=8, Bus="SATA", Removable=False),
            own("Another built in", disk=9, Bus="NVMe", Removable=False),
            own("An empty reader", disk=10, size=0)]

    def untouched():
        wrong = []
        for d in mine:
            with open(d["Image"], "rb") as handle:
                if handle.read() != old:
                    wrong.append("%s WAS WRITTEN" % d["Name"])
        return wrong
    t.chooses("the computer's own disks are not in the list", both, [zero2], ["2", "1", "y"], 0,
              ["There is no card with the number '2'.", "Done:"], mine,
              never=[d["Name"] for d in mine])
    t.chooses("nothing but the computer's own disks", both, [], ["1", "", "q"], 1,
              ["None.", "Nothing written."], mine, never=[d["Name"] for d in mine])
    for d in mine:
        t.chooses("%s, named with -Disk" % d["Name"], both, [], ["y"], 1,
                  ["Disk %d is not a card or a USB disk in this PC. Nothing written." % d["Disk"]],
                  mine, options=("-Disk", str(d["Disk"])))
    t.chooses("a disk that is not there, named with -Disk", both, [], ["y"], 1,
              ["Disk 0 is not a card or a USB disk in this PC."], mine, options=("-Disk", "0"))
    photos = t.drive("Photos", {"holiday.jpg": b"a picture"}, old, disk=11)
    mine.append(photos)
    t.chooses("a card that is not Braino's, named with -Disk", both, [], ["y"], 1,
              ["Disk 11 (Photos) is not a Braino card. Nothing written."], [photos],
              options=("-Disk", "11"))

    # The rights. "asks" above starts the file again, as pressing Yes does.
    said = "Without administrator rights a Raspberry Pi card cannot be updated"
    t.chooses("the rights: there already", both, [zero2], ["1", "y"], 0, ["Done:"],
              never=["press Yes"], rights="has them")
    t.chooses("the rights: refused, and a Pi card has no number", both, [same(zero2)],
              ["1", "q"], 1, [said, "Braino, Raspberry Pi Zero 2 W: needs administrator rights",
                              "Nothing written.", "Press Enter to close this window"],
              rights="refused")
    first = t.drive("Pi", {PI_FILE["rpizero2w"]: b"x"}, old, disk=21)
    mine.append(first)
    t.chooses("the rights: refused, and a Pi card named with -Disk", both, [], ["y"], 1,
              [said, "Disk 21 (Pi) needs administrator rights. Nothing written."], [first],
              options=("-Disk", "21"), rights="refused")
    # An update given by hand, from a folder of its own, through the second
    # start: the other board's, so that using the one beside the file shows.
    named = os.path.join(t.new_folder(), "my updates (2) & more")
    os.mkdir(named)
    for end_ in (".zip", ".sha256"):
        shutil.copy(both[1][:-4] + end_, named)
    second = t.drive("Pi", {PI_FILE["rpizero2w"]: b"x"}, old, disk=22)
    mine.append(second)
    t.chooses("-Update and -Disk reach the second start", both, [], ["y"], 1,
              ["This card is a Raspberry Pi Zero 2 W's, and the update is for the Raspberry Pi Zero W / WH."],
              [second], options=("-Disk", "22", "-Update",
                                 os.path.join(named, os.path.basename(both[1]))))
    t.chooses("a word it does not know", both, [same(zero2)], ["1", "y"], 1,
              ["'-Force 1' is not something this updater knows."], options=("-Force", "1"))
    t.chooses("no update beside it, and none to download", [], [same(zero2)], ["1", "y"], 1,
              ["No braino-rpizero2w-update.zip beside the script."])
    t.chooses("the download fails: the update beside it, and its version before the Y", both,
              [same(zero2)], ["1", "n"], 1,
              ["The newest update could not be downloaded (a made-up failure).", "which may be older",
               "The update: Braino %s for" % version, "Put Braino %s on this card?" % version,
               "Nothing written."], download="fails")
    t.chooses("the download fails, and no update beside it", [], [same(zero2)], ["1", "y"], 1,
              ["The update could not be downloaded (a made-up failure). Nothing written."],
              download="fails")
    t.chooses("a plain folder and name", both, [zero2], ["1", "y"], 0, ["Done:"],
              place=("Downloads", os.path.basename(SCRIPT)))
    t.chooses("a folder with every sign Windows allows", both, [zero2], ["1", "y"], 0, ["Done:"],
              place=("it's 100% [mine]; ^so! #1, $home `x", os.path.basename(SCRIPT)))

    update = os.path.join(t.new_folder(), "braino-rg40xxv-update.zip")
    with zipfile.ZipFile(update, "w") as archive:
        for f in HANDHELD_FILES:
            archive.writestr(f, b"new " + f.encode())
        archive.writestr("braino-update.txt", "board=rg40xxv\nversion=5.98.7\n")
    with open(update, "rb") as handle:
        t.checksum(update, sha(handle.read()))

    def drives():
        files = {f: b"old " + f.encode() for f in HANDHELD_FILES}
        return [stick, t.drive("First", dict(files, **{"mine.txt": b"kept"})),
                t.drive("Second", files)]
    t.handheld("RG40XX V: the second of two cards", update, drives(), ["2", "y"], 0,
               ["Braino, Anbernic RG40XX V", "Second", "Put Braino 5.98.7 on this card?", "Done."], 2)
    # Another Linux for the same console has every file of a Braino card.
    other = t.drive("Another Linux", {f: b"theirs" for f in HANDHELD_FILES}, disk=31, Label="ROCKNIX")
    t.handheld("RG40XX V: another Linux's card has no number", update, [other], ["1", "q"], 1,
               ["Another Linux", "not a Braino card", "None of them is a card that can be updated."],
               None)
    t.handheld("RG40XX V: another Linux's card, named with -Disk", update, [other], ["y"], 1,
               ["Disk 31 (Another Linux) is not a Braino card. Nothing written."], None,
               options=("-Disk", "31"))
    t.handheld("RG40XX V: the download fails, and the version is said before the Y", update,
               drives(), ["1", "n"], 1,
               ["The newest update could not be downloaded (a made-up failure).", "which may be older",
                "The update: Braino 5.98.7 for the Anbernic RG40XX V.",
                "Put Braino 5.98.7 on this card?", "Nothing written."], None, download="fails")
    t.handheld("RG40XX V: a file of the owner's stays", update, drives(), ["1", "y"], 0, ["Done."], 1)
    t.handheld("RG40XX V: updated though the rights are refused", update, drives(), ["1", "y"], 0,
               [said, "Done."], 1, rights="refused")
    t.handheld("RG40XX V: no at the end", update, drives(), ["1", "n"], 1, ["Nothing written."], None)
    t.handheld("RG40XX V: nobody there", update, drives(), [], 1, ["Nothing written."], None)

    def handheld_update(change):
        """The update with its files changed, and a checksum that matches."""
        with zipfile.ZipFile(update) as archive:
            parts = {n: archive.read(n) for n in archive.namelist()}
        change(parts)
        out = os.path.join(t.new_folder(), os.path.basename(update))
        with zipfile.ZipFile(out, "w") as archive:
            for name, content in parts.items():
                archive.writestr(name, content)
        with open(out, "rb") as handle:
            t.checksum(out, sha(handle.read()))
        return out
    not_ours = "This is not a Braino update for the RG40XX V."
    t.handheld("RG40XX V: something more in the update",
               handheld_update(lambda p: p.update({"players.txt": b"x"})), drives(), ["1", "y"], 1,
               [not_ours], None)
    t.handheld("RG40XX V: an update from before 5.17, which names no version",
               handheld_update(lambda p: p.pop("braino-update.txt")), drives(), ["1", "y"], 0,
               ["it was made before Braino 5.17", "Put this older Braino on this card?", "Done."], 1)
    for wrong_list in ("board=rpizerow\nversion=5.98.7\n", "board=rg40xxv\n"):
        t.handheld("RG40XX V: a list saying %s" % wrong_list.split("\n")[0],
                   handheld_update(lambda p: p.update({"braino-update.txt": wrong_list})), drives(),
                   ["1", "y"], 1, ["names another console, or no version"], None)
    t.handheld("RG40XX V: a file missing from the update", handheld_update(lambda p: p.pop("Image")),
               drives(), ["1", "y"], 1, [not_ours], None)
    spoiled = os.path.join(t.new_folder(), os.path.basename(update))
    shutil.copy(update, spoiled)
    t.checksum(spoiled, sha(b"another"))
    t.handheld("RG40XX V: a wrong checksum", spoiled, drives(), ["1", "y"], 1,
               ["Download it again."], None)
    alone = os.path.join(t.new_folder(), os.path.basename(update))
    shutil.copy(update, alone)
    t.handheld("RG40XX V: no .sha256 file", alone, drives(), ["1", "y"], 1,
               ["No braino-rg40xxv-update.zip beside the script."], None)

    t.start(lambda: this_computer(t.script), "this computer's own disk is not among the cards")
    t.start(lambda: readable(t.script), "the file is plain text with Windows' line endings")
    return untouched


def this_computer(script):
    """The updater's own question to Windows, on the computer this runs on.
    It only reads what Windows says is there."""
    with open(script, encoding="ascii") as handle:
        asks = part_between(handle.read(), "# ---- What is plugged in.", "# ---- End of what is plugged in.")
    if not asks:
        return ["the updater has no part that asks what is plugged in"], ""
    asks += ("\n$all = @(Get-EveryDisk); $cards = @(Get-Plugged)\n"
             "$own = \"$($env:SystemDrive)\\\"\n"
             "'windows=' + @($all | Where-Object { $_.Roots -contains $own -and $_.Own }).Count\n"
             "'offered=' + @($cards | Where-Object { $_.Roots -contains $own -or $_.Own }).Count\n")
    env = {k: v for k, v in os.environ.items() if k.upper() != "PSMODULEPATH"}
    done = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", "-"],
                          input=("& {\n%s}\n\n" % asks).encode(), stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, env=env, timeout=300)
    printed = done.stdout.decode("utf-8", "replace")
    wrong = []
    if "windows=1" not in printed:
        wrong.append("it did not find the disk Windows runs from")
    if "offered=0" not in printed:
        wrong.append("IT OFFERS THE DISK WINDOWS RUNS FROM")
    return wrong, printed


def readable(script):
    with open(script, "rb") as handle:
        text = handle.read()
    wrong = []
    if not text.isascii() or any(c < 32 and c not in b"\r\n" for c in text):
        wrong.append("it has something in it that is not plain text")
    if text.count(b"\n") != text.count(b"\r\n"):
        wrong.append("it has a line without a carriage return, where cmd can lose its place")
    kept = subprocess.run(["git", "check-attr", "eol", "--", os.path.relpath(SCRIPT, ROOT)],
                          cwd=ROOT, stdout=subprocess.PIPE).stdout.decode()
    if "eol: crlf" not in kept:
        wrong.append(".gitattributes does not keep its line endings, so a release would ship others")
    return wrong, kept


def blank_table(image):
    image = bytearray(image)
    image[510:512] = b"\0\0"
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--script", default=SCRIPT, help="the updater to test")
    parser.add_argument("--jobs", type=int, default=min(4, os.cpu_count() or 1))
    parser.add_argument("only", nargs="*", help="run only the cases with these words in the name")
    args = parser.parse_args()
    if os.name != "nt":
        sys.exit("pi_update_test: the updater runs on Windows, and so does its test")
    with tempfile.TemporaryDirectory(prefix="braino-pi-update-") as folder:
        t = Test(folder, os.path.abspath(args.script), args.jobs, " ".join(args.only))
        cases(t)
        untouched = lists(t)
        t.finish()
        t.judge("no made-up disk of the computer's own was written", untouched(), "")
    if not t.ran:
        sys.exit("pi_update_test: no case has '%s' in its name" % t.only)
    if t.failures:
        print("pi_update_test: %d FAILED: %s" % (len(t.failures), "; ".join(t.failures)))
        return 1
    if t.only:
        print("pi_update_test: %d case(s) passed; the rest were not run" % t.ran)
        return 0
    print("pi_update_test: OK -- the card is updated with the players' partition the same byte for "
          "byte, and every wrong update, wrong card and disk of the computer's own is refused "
          "with nothing written")
    return 0


if __name__ == "__main__":
    sys.exit(main())
