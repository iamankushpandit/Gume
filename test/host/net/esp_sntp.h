// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* lwIP's SNTP client for internet_requests_test.cpp, ahead of host/shim's on
 * the include path: that one is never running, and the test has to see
 * whether the firmware started a client and whether it stopped it. */

struct timeval;
typedef void (*sntp_sync_time_cb_t)(struct timeval* tv);

void sntp_stop();
bool sntp_enabled();
extern sntp_sync_time_cb_t sntpAnswered;   // who it tells of an answer
inline void sntp_set_time_sync_notification_cb(sntp_sync_time_cb_t cb) { sntpAnswered = cb; }
