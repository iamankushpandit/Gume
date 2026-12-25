// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/WasmFiles.h"

#include <stdio.h>
#include <string.h>

#include "wasm/CardGame.h"
#include "wasm/CardGrant.h"

/* What discovery knows of one app, the same on every platform: the name and
 * size the platform found, and what the folder's listing says. */
void WasmFiles::describe(Found& f, const char* name, uint32_t bytes) {
    f = Found();
    snprintf(f.name, sizeof(f.name), "%s", name);
    f.bytes = bytes;
    f.place = listingPlace();
    f.memoryKb = CardGame::MEMORY_DEFAULT_KB;
    f.verdict = static_cast<uint8_t>(CardGame::Verdict::Ok);
    /* The file is hashed as the folder is read: an approval covers the
     * file, not only its name (CardGrant::Approvals). Discovery reads only
     * a folder a look may open, so nothing is read that was not already. */
    f.hashed = codeHash(f.hash);

    char text[CardGame::LISTING_MAX + 1];
    const int32_t len = listingRead(text, sizeof(text));
    if (len < 0) return;    // a bare <name>.wasm: nothing to judge
    f.folder = true;
    CardGame::Listing listing;
    const CardGame::Verdict v = CardGame::parse(text, static_cast<size_t>(len), name, listing);
    f.verdict = static_cast<uint8_t>(v);
    if (v != CardGame::Verdict::Ok) return;
    /* A listing that names its file must name this one: a copy cut short,
     * or a file swapped under its listing, is refused here, so it is never
     * offered and can never be approved. */
    if (listing.sha256[0] != 0 && !(f.hashed && CardGrant::sameHex(listing.sha256, f.hash))) {
        f.verdict = static_cast<uint8_t>(CardGame::Verdict::WrongFile);
        return;
    }
    f.needs = listing.needs;
    f.betterWith = listing.betterWith;
    f.version = listing.version;
    f.memoryKb = listing.memoryKb;
    snprintf(f.title, sizeof(f.title), "%s", listing.title);
    snprintf(f.subtitle, sizeof(f.subtitle), "%s", listing.subtitle);
}

#endif  // GUME_CARD_GAMES
