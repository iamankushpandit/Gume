// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Three C library calls a Linux build has and Emscripten's does not.
 *
 * pthread_setname_np names a thread for a debugger; a browser has none to
 * show it to. settimeofday is how the firmware sets the clock from NTP, and
 * the web build has no network, so it is never asked -- and a page could not
 * set the computer's clock anyway. Both succeed and do nothing. renameat2
 * swaps two files; its answer here is that it cannot, and HostErase.cpp then
 * renames, as it does on a card whose file system cannot swap either. */

#include <cerrno>
#include <pthread.h>
#include <sys/time.h>

extern "C" {

int pthread_setname_np(pthread_t, const char*) { return 0; }

int settimeofday(const struct timeval*, const struct timezone*) { return 0; }

int renameat2(int, const char*, int, const char*, unsigned) {
    errno = ENOSYS;
    return -1;
}

}   // extern "C"
