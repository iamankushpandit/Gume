// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* An ESP32's own flash, for internet_requests_test.cpp: what
 * hal/SecretStoreEsp32.cpp asks of it and host/shim has no answer to, because
 * no host build compiles that file. */

#include "esp_system.h"

esp_err_t nvs_flash_erase();
esp_err_t nvs_flash_init();
