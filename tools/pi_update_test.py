# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Runs the Raspberry Pi card update for real, on made-up cards.

    python tools/pi_update_test.py            # on Windows: it runs PowerShell 5.1

host/rpizero2w/update-card.ps1 writes a release over a card that has players
on it. A mistake in it could erase them, so this test makes small card images
laid out as host/rpizero2w/board/genimage.cfg lays a card out, packs updates
from them with the real tools/pack_pi_update.py, and runs the script on them:

  - an update for each board, one card FAT16 and one FAT32: the boot and
    system partitions become the update's, and every other byte of the card
    -- the partition table, the gaps, BRAINODATA -- stays what it was;
  - the same update again, and one over a card pulled out half-way;
  - every refusal it can make about an update or a card, each with its own
    words, exit code 1, and not one byte of the card changed;
  - a card that does not hold what was written, and a players' partition that
    changed meanwhile: the script must say so. A copy of the script with one
    line added spoils the byte, between its writing and its reading back.

IT NEVER TOUCHES A REAL DISK. Every run is given -CardImage and a regular
file in a folder this test made, never -Disk; without -Disk the script has no
disk to open. So the parts that need a card in a reader are not tested here:
finding cards, the administrator check, typing the disk number again, and
locking the card's drive letter.

card-update.yml runs this on Windows for every pull request and every
release, and nothing is published unless it passes
(tools/check_release_gate.py).

--script tests another copy of update-card.ps1, --jobs says how many cards at
once, and words after the options run only the cases with them in the name.
"""

import argparse
import hashlib
import os
import random
import struct
import subprocess
import sys
import tempfile
import threading
import zipfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPT = os.path.join(ROOT, "host", "rpizero2w", "update-card.ps1")
PACKER = os.path.join(ROOT, "tools", "pack_pi_update.py")
MIB = 1 << 20
KERNEL = {"rpizero2w": b"IMAGE      ", "rpizerow": b"ZIMAGE     "}
OTHER = {"rpizero2w": "rpizerow", "rpizerow": "rpizero2w"}

# A card in small. The boot partition starts where a real one does; neither
# size is a whole number of the script's 4 MiB pieces, so the short last
# piece is written too.
BOOT_AT, BOOT, SYSTEM, DATA = 4 * MIB, 6 * MIB, 10 * MIB, 3 * MIB


# Where update-card.ps1 has written the card and not yet read it back.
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
            return ["update-card.ps1 has no '%s' to spoil the card before" % READ_BACK.strip()], ""
        end = BOOT_AT + BOOT + SYSTEM
        expected = bytearray(image)
        expected[BOOT_AT:end] = release[BOOT_AT:end]
        expected[at] ^= 1
        spoil = ("    $f = [IO.File]::Open($script:dev, 'Open', 'ReadWrite', 'ReadWrite'); "
                 "$f.Position = %d; $f.WriteByte(%d); $f.Close()\n" % (at, expected[at]))
        script = os.path.join(self.new_folder(), "update-card.ps1")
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

    def run(self, update, image, script=None):
        """(exit code, what it printed, the card afterwards)"""
        path = os.path.join(self.new_folder(), "card.img")
        with open(path, "wb") as handle:
            handle.write(image)
        # Only ever a file this test made; see the note at the top.
        if not os.path.isfile(path) or not os.path.realpath(path).startswith(self.folder + os.sep):
            sys.exit("pi_update_test: %s is not a file this test made" % path)
        # PowerShell 7's module folders, handed on, stop 5.1 finding its own.
        env = {k: v for k, v in os.environ.items() if k.upper() != "PSMODULEPATH"}
        done = subprocess.run(
            ["powershell.exe", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass",
             "-File", script or self.script, "-Update", update, "-CardImage", path],
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            env=env, timeout=300)
        with open(path, "rb") as handle:
            after = handle.read()
        os.remove(path)
        return done.returncode, done.stdout.decode("utf-8", "replace"), after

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


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--script", default=SCRIPT, help="the update-card.ps1 to test")
    parser.add_argument("--jobs", type=int, default=min(4, os.cpu_count() or 1))
    parser.add_argument("only", nargs="*", help="run only the cases with these words in the name")
    args = parser.parse_args()
    if os.name != "nt":
        sys.exit("pi_update_test: update-card.ps1 runs on Windows, and so does its test")
    with tempfile.TemporaryDirectory(prefix="braino-pi-update-") as folder:
        t = Test(folder, os.path.abspath(args.script), args.jobs, " ".join(args.only))
        cases(t)
        t.finish()
    if not t.ran:
        sys.exit("pi_update_test: no case has '%s' in its name" % t.only)
    if t.failures:
        print("pi_update_test: %d FAILED: %s" % (len(t.failures), "; ".join(t.failures)))
        return 1
    if t.only:
        print("pi_update_test: %d case(s) passed; the rest were not run" % t.ran)
        return 0
    print("pi_update_test: OK -- the card is updated with the players' partition the same byte for "
          "byte, and every wrong update and wrong card is refused with nothing written")
    return 0


if __name__ == "__main__":
    sys.exit(main())
