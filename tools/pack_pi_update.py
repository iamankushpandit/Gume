#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Packs a Raspberry Pi card image's update: its boot and system partitions,
and nothing of the players'.

    python3 tools/pack_pi_update.py ~/braino-rpizero2w/out/images rpizero2w

Reads braino-<board>.img -- the image that was built and started in QEMU --
and writes braino-<board>-update.zip and braino-<board>-update.sha256 beside
it. The zip holds three files:

  boot.vfat           partition 1 of the image, byte for byte
  rootfs.ext4         partition 2 of the image, byte for byte
  braino-update.txt   which board, which version, where each partition
                      starts, how long it is and its SHA-256, and where
                      the data partition starts

host/card-update/Update-Braino-Card.cmd writes the two partitions over the same two
on a card that already has Braino, and never touches the third, BRAINODATA,
which holds the players, their scores and levels, the settings and the
Wi-Fi network. It refuses a card whose partitions do not start and end where
this file says, so a release that moves them cannot be put over an older
card; tools/check_release_gate.py pins the layout for that reason.

The parts are taken out of the image rather than packed from boot.vfat and
rootfs.ext4 in the same folder, so the update is exactly what the image
holds. Those two files are compared with what was taken, as a check that the
image is the one genimage just made.
"""

import argparse
import hashlib
import os
import re
import struct
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SECTOR = 512
CHUNK = 4 << 20

# What each board's boot partition carries that the other's does not: the
# kernel. genimage.cfg names it; the updater tells the boards apart the
# same way.
KERNEL = {"rpizero2w": "IMAGE", "rpizerow": "ZIMAGE"}
BOOT_FILES = ("BOOTCODE.BIN", "START.ELF")
LABELS = ("BRAINO", "BRAINOSYS", "BRAINODATA")
TYPES = (0x0C, 0x83, 0x83)
# The date every entry in the zip carries, so two packs of one image are
# the same bytes.
ZIP_DATE = (1980, 1, 1, 0, 0, 0)


def fail(message):
    print("pack_pi_update: " + message, file=sys.stderr)
    sys.exit(1)


def partitions(head):
    """[(type, start, length)] in bytes, from an MBR."""
    if head[510:512] != b"\x55\xaa":
        fail("no partition table")
    found = []
    for i in range(4):
        entry = head[446 + 16 * i:462 + 16 * i]
        kind = entry[4]
        start, count = struct.unpack_from("<II", entry, 8)
        if kind:
            found.append((kind, start * SECTOR, count * SECTOR))
    return found


def fat_root(image, start):
    """(volume label, set of 8.3 names) in the root of the FAT at start."""
    image.seek(start)
    boot = image.read(SECTOR)
    per_sector, per_cluster, reserved, fats, root_entries = struct.unpack_from("<HBHBH", boot, 11)
    fat16_size = struct.unpack_from("<H", boot, 22)[0]
    fat32_size, = struct.unpack_from("<I", boot, 36)
    fat_size = fat16_size or fat32_size
    if per_sector not in (512, 1024, 2048, 4096) or not per_cluster or not fats:
        fail("partition 1 is not FAT")
    first_data = reserved + fats * fat_size + (root_entries * 32 + per_sector - 1) // per_sector
    if root_entries:
        image.seek(start + (reserved + fats * fat_size) * per_sector)
        root = image.read(root_entries * 32)
    else:
        # FAT32: the root is a chain of clusters.
        cluster = struct.unpack_from("<I", boot, 44)[0]
        root = b""
        for _ in range(64):
            if cluster < 2 or cluster >= 0x0FFFFFF8:
                break
            image.seek(start + (first_data + (cluster - 2) * per_cluster) * per_sector)
            root += image.read(per_cluster * per_sector)
            image.seek(start + reserved * per_sector + cluster * 4)
            cluster = struct.unpack("<I", image.read(4))[0] & 0x0FFFFFFF
    label, names = "", set()
    for i in range(0, len(root), 32):
        entry = root[i:i + 32]
        if entry[0] == 0:
            break
        if entry[0] == 0xE5 or entry[11] == 0x0F:
            continue
        base = entry[0:8].decode("latin-1").rstrip()
        ext = entry[8:11].decode("latin-1").rstrip()
        if entry[11] & 0x08:
            label = (base + ext).strip()
        else:
            names.add(base + ("." + ext if ext else ""))
    return label, names


def ext4_label(image, start):
    image.seek(start + 1024)
    block = image.read(1024)
    if struct.unpack_from("<H", block, 0x38)[0] != 0xEF53:
        return None
    return block[0x78:0x88].split(b"\0", 1)[0].decode("latin-1")


def version():
    with open(os.path.join(ROOT, "include", "AppVersion.h"), encoding="utf-8") as handle:
        match = re.search(r'#define\s+BRAINO_VERSION\s+"([^"]+)"', handle.read())
    if not match:
        fail("no BRAINO_VERSION in include/AppVersion.h")
    return match.group(1)


def sha256_of(image, start, length):
    digest = hashlib.sha256()
    image.seek(start)
    left = length
    while left:
        block = image.read(min(CHUNK, left))
        if not block:
            fail("the image ends inside a partition")
        digest.update(block)
        left -= len(block)
    return digest.hexdigest()


def same_as_file(image, start, length, path):
    """Whether the partition holds the file and nothing but zeros after it."""
    if not os.path.exists(path):
        return True
    size = os.path.getsize(path)
    if size > length:
        return False
    image.seek(start)
    with open(path, "rb") as handle:
        while True:
            want = handle.read(CHUNK)
            if not want:
                break
            if image.read(len(want)) != want:
                return False
    left = length - size
    while left:
        block = image.read(min(CHUNK, left))
        if block.strip(b"\0"):
            return False
        left -= len(block)
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("images", help="the folder holding braino-<board>.img")
    parser.add_argument("board", choices=sorted(KERNEL))
    args = parser.parse_args()

    name = "braino-%s" % args.board
    path = os.path.join(args.images, name + ".img")
    if not os.path.exists(path):
        fail("no %s" % path)
    with open(path, "rb") as image:
        parts = partitions(image.read(SECTOR))
        if [p[0] for p in parts] != list(TYPES):
            fail("%s: expected three partitions, FAT then two Linux; found types %s"
                 % (path, [hex(p[0]) for p in parts]))
        (_, boot, boot_len), (_, system, system_len), (_, data, _) = parts
        if not boot + boot_len <= system < system + system_len <= data:
            fail("%s: the partitions overlap or are out of order" % path)
        label, names = fat_root(image, boot)
        found = (label, ext4_label(image, system), ext4_label(image, data))
        if found != LABELS:
            fail("%s: partition labels %s, expected %s" % (path, found, LABELS))
        for want in BOOT_FILES + (KERNEL[args.board],):
            if want not in names:
                fail("%s: no %s on the boot partition, so it is not %s's card"
                     % (path, want, args.board))
        for start, length, part in ((boot, boot_len, "boot.vfat"), (system, system_len, "rootfs.ext4")):
            if not same_as_file(image, start, length, os.path.join(args.images, part)):
                fail("%s: the image's partition differs from %s beside it" % (path, part))

        manifest = "".join("%s=%s\n" % kv for kv in (
            ("board", args.board),
            ("version", version()),
            ("boot_offset", boot), ("boot_size", boot_len),
            ("boot_sha256", sha256_of(image, boot, boot_len)),
            ("system_offset", system), ("system_size", system_len),
            ("system_sha256", sha256_of(image, system, system_len)),
            ("data_offset", data),
        ))

        out = os.path.join(args.images, name + "-update.zip")
        with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
            info = zipfile.ZipInfo("braino-update.txt", ZIP_DATE)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            archive.writestr(info, manifest)
            for start, length, part in ((boot, boot_len, "boot.vfat"), (system, system_len, "rootfs.ext4")):
                info = zipfile.ZipInfo(part, ZIP_DATE)
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = 0o644 << 16
                info.file_size = length
                image.seek(start)
                with archive.open(info, "w") as entry:
                    left = length
                    while left:
                        block = image.read(min(CHUNK, left))
                        entry.write(block)
                        left -= len(block)

    digest = hashlib.sha256()
    with open(out, "rb") as handle:
        for block in iter(lambda: handle.read(CHUNK), b""):
            digest.update(block)
    with open(os.path.join(args.images, name + "-update.sha256"), "w", encoding="ascii", newline="\n") as handle:
        handle.write("%s  %s\n" % (digest.hexdigest(), os.path.basename(out)))
    print(manifest, end="")
    print("%s  %d bytes  sha256 %s" % (out, os.path.getsize(out), digest.hexdigest()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
