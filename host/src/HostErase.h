// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What Braino changes or deletes in its data folder does not stay on the card.
 *
 * Renaming a new file over an old one gives the old one's place back and no
 * more, and so does deleting it: the bytes are there until something else is
 * written over them, which may be never. In nvs.txt and the practice files
 * those are the players' names, scores and practice, and the Wi-Fi network --
 * sealed, with a key that comes from the console itself (HostSecret.h) and so
 * goes with it when it is given away. A console that was reset still had its
 * old network in every copy of nvs.txt written since it was joined. So the old
 * file is overwritten where it lies, and the zeros are out on the card, before
 * its place is given back.
 *
 * What a program cannot reach it cannot overwrite: a memory card moves blocks
 * about by itself, and some file systems never write in one place twice
 * (btrfs, Android's F2FS). PRIVACY.md says so. */

#include <string>

namespace HostErase {

/* `made`, a file written and synced, becomes `path`; what `path` was is
 * overwritten and gone. False when that could not be done, and then both are
 * as they were.
 *
 * A power cut at any moment leaves `path` whole, the old one or the new: the
 * old one is not touched until the new one's name is out on the card. Until it
 * has been overwritten the old one is called `made`, so whoever writes files
 * this way calls remove(made) as it starts, for a change that was cut short.
 * Only where the file system cannot exchange two names (exFAT; Android) has it
 * no name for those few milliseconds, and a power cut in them leaves it. */
bool replace(const std::string& made, const std::string& path);

/* Overwrites a file and deletes it. False when there is none; and when the
 * folder cannot be synced, which leaves it there: the card may still have it
 * under another name, one that the next start reads. */
bool remove(const std::string& path);

}   // namespace HostErase
