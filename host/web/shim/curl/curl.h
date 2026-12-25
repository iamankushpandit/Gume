// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The web build has no network: every request fails before anything is
 * sent. Enough of libcurl's names for host/src/HostNet.cpp to compile. */
#pragma once
#include <cstddef>

typedef void CURL;
typedef int CURLcode;
typedef int CURLoption;
typedef int CURLINFO;
#define LIBCURL_VERSION_NUM 0x080b01
#define CURLE_OK 0
#define CURLE_COULDNT_CONNECT 7
#define CURLE_OPERATION_TIMEDOUT 28
#define CURL_GLOBAL_DEFAULT 3
#define CURL_IPRESOLVE_V4 1
#define CURLPROTO_HTTP 1
#define CURLPROTO_HTTPS 2
enum {
    CURLOPT_URL = 1, CURLOPT_WRITEFUNCTION, CURLOPT_WRITEDATA, CURLOPT_TIMEOUT_MS,
    CURLOPT_CONNECTTIMEOUT_MS, CURLOPT_NOSIGNAL, CURLOPT_FOLLOWLOCATION, CURLOPT_MAXREDIRS,
    CURLOPT_IPRESOLVE, CURLOPT_PROTOCOLS, CURLOPT_REDIR_PROTOCOLS, CURLOPT_PROTOCOLS_STR,
    CURLOPT_REDIR_PROTOCOLS_STR
};
#define CURLINFO_RESPONSE_CODE 2

inline CURLcode curl_global_init(long) { return CURLE_OK; }
inline CURL* curl_easy_init() { return nullptr; }
template <typename T> inline CURLcode curl_easy_setopt(CURL*, int, T) { return CURLE_OK; }
inline CURLcode curl_easy_perform(CURL*) { return CURLE_COULDNT_CONNECT; }
template <typename T> inline CURLcode curl_easy_getinfo(CURL*, int, T) { return CURLE_OK; }
inline void curl_easy_cleanup(CURL*) {}
