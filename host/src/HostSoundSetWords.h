// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What Settings and the serial console call the sets of sounds
 * (src/hal/SoundSets.h). In a file of their own under host/, which the
 * translation catalogue gives to the Linux and Android tables alone
 * (tools/lang_catalog.py): a board has one set, so it carries no word for
 * choosing between them. */

#include "ui/Lang.h"

namespace HostSoundSetWords {

constexpr const char* CONTROL = Lang::key("Sound set: %s");
constexpr const char* AS_THE_THEME = Lang::key("As the theme");
constexpr const char* SMOOTH = Lang::key("Smooth");
constexpr const char* WOODEN = Lang::key("Wooden");
constexpr const char* ARCADE = Lang::key("Arcade");
constexpr const char* BELLS = Lang::key("Bells");
constexpr const char* BUBBLES = Lang::key("Bubbles");
constexpr const char* STRINGS = Lang::key("Strings");
constexpr const char* SPACE = Lang::key("Space");
constexpr const char* DRUMS = Lang::key("Drums");

}  // namespace HostSoundSetWords
