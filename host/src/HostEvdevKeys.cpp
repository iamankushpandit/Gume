// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Keys from the kernel's input devices. See HostEvdevKeys.h. */

#include "HostEvdevKeys.h"

#if GUME_HOST_DRM

#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace HostEvdevKeys {
namespace {

struct Device {
    int fd = -1;
    std::string path;
};

std::vector<Device> devices;
std::chrono::steady_clock::time_point nextScan{};

bool hasBit(const unsigned long* bits, unsigned bit) {
    constexpr unsigned PER = sizeof(unsigned long) * 8;
    return (bits[bit / PER] >> (bit % PER)) & 1UL;
}

/* A keyboard or a remote: something to press with, and the four ways. */
bool wanted(int fd) {
    unsigned long keys[(KEY_MAX + 1) / (sizeof(unsigned long) * 8) + 1] = {};
    if (::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) < 0) return false;
    const bool press = hasBit(keys, KEY_ENTER) || hasBit(keys, KEY_OK) || hasBit(keys, KEY_SELECT);
    const bool arrows = hasBit(keys, KEY_UP) && hasBit(keys, KEY_DOWN) && hasBit(keys, KEY_LEFT) &&
                        hasBit(keys, KEY_RIGHT);
    return press && arrows;
}

void scan() {
    DIR* d = ::opendir("/dev/input");
    if (!d) return;
    while (const dirent* e = ::readdir(d)) {
        if (std::strncmp(e->d_name, "event", 5) != 0) continue;
        const std::string path = std::string("/dev/input/") + e->d_name;
        bool known = false;
        for (const Device& dev : devices) known = known || dev.path == path;
        if (known) continue;
        const int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        if (!wanted(fd)) {
            ::close(fd);
            continue;
        }
        char name[128] = "?";
        ::ioctl(fd, EVIOCGNAME(sizeof(name)), name);
        std::printf("[keys] %s: %s\n", path.c_str(), name);
        devices.push_back(Device{fd, path});
    }
    ::closedir(d);
}

}   // namespace

SDL_Keycode translate(unsigned code) {
    switch (code) {
        case KEY_ENTER:
        case KEY_KPENTER:
        case KEY_OK:
        case KEY_SELECT:
        case KEY_SPACE: return SDLK_RETURN;
        case KEY_ESC:
        case KEY_BACKSPACE:
        case KEY_HOME:
        case KEY_HOMEPAGE: return SDLK_ESCAPE;
        case KEY_BACK:
        case KEY_EXIT: return SDLK_AC_BACK;
        case KEY_UP: return SDLK_UP;
        case KEY_DOWN: return SDLK_DOWN;
        case KEY_LEFT: return SDLK_LEFT;
        case KEY_RIGHT: return SDLK_RIGHT;
        case KEY_PAGEUP:
        case KEY_CHANNELUP:
        case KEY_PREVIOUS: return SDLK_PAGEUP;
        case KEY_PAGEDOWN:
        case KEY_CHANNELDOWN:
        case KEY_NEXT: return SDLK_PAGEDOWN;
        case KEY_M:
        case KEY_MENU:
        case KEY_CONTEXT_MENU: return SDLK_m;
        case KEY_L: return SDLK_l;
        case KEY_K:
        case KEY_MUTE: return SDLK_k;
        case KEY_Z: return SDLK_z;
        case KEY_X: return SDLK_x;
        case KEY_F12: return SDLK_F12;
        default: return SDLK_UNKNOWN;
    }
}

void poll(void (*onKey)(SDL_Keycode key, bool down)) {
    const auto now = std::chrono::steady_clock::now();
    if (now >= nextScan) {
        nextScan = now + std::chrono::seconds(2);
        scan();
    }
    for (size_t i = 0; i < devices.size();) {
        input_event ev[16];
        bool gone = false;
        for (;;) {
            const ssize_t n = ::read(devices[i].fd, ev, sizeof(ev));
            if (n < 0) {
                gone = errno != EAGAIN && errno != EWOULDBLOCK;
                break;
            }
            if (n == 0) break;
            for (size_t k = 0; k < static_cast<size_t>(n) / sizeof(input_event); ++k) {
                if (ev[k].type != EV_KEY || ev[k].value == 2) continue;   // 2: autorepeat
                const SDL_Keycode key = translate(ev[k].code);
                if (key != SDLK_UNKNOWN) onKey(key, ev[k].value == 1);
            }
        }
        if (gone) {   // unplugged
            std::printf("[keys] %s: gone\n", devices[i].path.c_str());
            ::close(devices[i].fd);
            devices.erase(devices.begin() + static_cast<long>(i));
        } else {
            ++i;
        }
    }
}

}   // namespace HostEvdevKeys

#endif   // GUME_HOST_DRM
