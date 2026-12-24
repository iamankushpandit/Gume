// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "HostErase.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>

namespace {

/* Whether the names in the folder `path` is in are out on the card. EINVAL is
 * a file system that has no sync for a folder (a network share): there is
 * nothing to wait for, and waiting would mean that nothing is saved again. */
bool syncFolderOf(const std::string& path) {
    const int fd = ::open(path.substr(0, path.rfind('/')).c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) return false;
    const bool out = ::fsync(fd) == 0 || errno == EINVAL;
    ::close(fd);
    return out;
}

/* Never through a symbolic link: what one leads to is not Braino's. */
int openOld(const std::string& path) { return ::open(path.c_str(), O_WRONLY | O_NOFOLLOW | O_CLOEXEC); }

/* Zeros over all of an open file, and out to the card. Not where it has more
 * names than `ours`: another one is a copy that somebody made. */
void overwrite(int fd, nlink_t ours) {
    struct stat st;
    if (::fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_nlink > ours) return;
    static const char zeros[4096] = {0};
    for (off_t at = 0; at < st.st_size;) {
        const ssize_t n = ::pwrite(fd, zeros, std::min<off_t>(st.st_size - at, sizeof(zeros)), at);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        at += n;
    }
    ::fdatasync(fd);
}

}   // namespace

bool HostErase::replace(const std::string& made, const std::string& path) {
#if defined(RENAME_EXCHANGE) && !defined(__ANDROID__)
    if (::renameat2(AT_FDCWD, made.c_str(), AT_FDCWD, path.c_str(), RENAME_EXCHANGE) == 0) {
        remove(made);
        return true;
    }
#endif
    /* No file there yet, or names that cannot be exchanged. An open file keeps
     * its place on the card, without a name too. */
    const int old = openOld(path);
    const bool done = std::rename(made.c_str(), path.c_str()) == 0;
    if (done && syncFolderOf(path) && old >= 0) overwrite(old, 0);
    if (old >= 0) ::close(old);
    return done;
}

bool HostErase::remove(const std::string& path) {
    const int fd = openOld(path);
    if (fd < 0 && errno == ENOENT) return false;
    const bool out = syncFolderOf(path);
    if (out && fd >= 0) overwrite(fd, 1);
    if (fd >= 0) ::close(fd);
    return out && ::unlink(path.c_str()) == 0;
}
