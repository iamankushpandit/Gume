// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

/* A console reply gathered into one write per line.
 *
 * A command's reply is written a field at a time -- `ok`, then each key, then
 * the line end -- and other tasks log to the same port meanwhile: the power
 * task's `[power]` line, the watchdog's monitor, the battery's. Each of those
 * is one write and the port keeps a write whole, but a reply in pieces could
 * still be cut by one of them, and "every reply is exactly one line" is what
 * every tool reading the port relies on. So the console hands its commands
 * this instead of the port: it keeps the bytes until the line ends and then
 * writes the line in one call.
 *
 * What it cannot keep out is a line that does not go through Serial. On a
 * board NimBLE logs with printf() and the Arduino core with ets_printf(), and
 * neither takes the lock a write to Serial holds, so one of theirs can still
 * land inside a reply. NimBLE is held at warnings (platformio.ini), because
 * at the core's own level it printed a line for every device it heard; raise
 * it on a bench and replies arrive cut again.
 *
 * `Base` is the Print class (Arduino's, or the PC build's shim) and the
 * sink is any of them -- Serial in the firmware, a counter in
 * test/host/console_reply_test.cpp. A line longer than CAP goes out in
 * CAP-sized writes. The longest reply is `power`: about 750 bytes on a Linux
 * console that has been in all twelve states, and 850 on a board with every
 * field at its widest. Only Linux with every field at its widest, about
 * 1,100, would pass the 1,024 the console gives it. */
template <class Base, size_t CAP>
class WholeLines : public Base {
public:
    explicit WholeLines(Base& sink) : sink_(sink) {}

    using Base::write;
    size_t write(uint8_t c) override {
        put(&c, 1);
        return 1;
    }
    size_t write(const uint8_t* data, size_t len) override {
        put(data, len);
        return len;
    }

    /* Write whatever is left. The console calls it after every command, so a
     * reply that forgot its line end still goes out. */
    void finish() {
        if (len_ == 0) return;
        sink_.write(buf_, len_);
        len_ = 0;
    }

private:
    void put(const uint8_t* data, size_t len) {
        for (size_t i = 0; i < len; ++i) {
            buf_[len_++] = data[i];
            if (data[i] == '\n' || len_ == CAP) finish();
        }
    }

    Base& sink_;
    uint8_t buf_[CAP];
    size_t len_ = 0;
};
