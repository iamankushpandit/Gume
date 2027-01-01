// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>

/* Background supervisor for the main loop.
 *
 * Two independent layers, neither of which any game has to know about:
 *
 *  1. The ESP32 hardware task watchdog, subscribed to the Arduino loop task.
 *     If a frame ever takes longer than TIMEOUT_SECONDS the chip panics and
 *     reboots, so a hung game can never leave a player staring at a frozen
 *     screen.
 *  2. A low priority FreeRTOS monitor task pinned to core 0 that samples a
 *     heartbeat counter, frame times and heap once a second. It logs a stall
 *     warning well before the hardware watchdog fires, and keeps a breadcrumb
 *     in RTC memory (which survives a reset) recording which screen was up,
 *     how long the device had been running and how bad the heap had got.
 *
 * After a crash the breadcrumb is read back on the next boot, printed to the
 * serial log and -- only when the reset was unclean -- written to NVS so it
 * also survives a power cycle. lastRun() exposes it for a diagnostics screen.
 *
 * The hardware watchdog is armed lazily on the first feed() rather than in
 * begin(), because boot can legitimately block for minutes inside the touch
 * calibration wizard while it waits for a finger. Anything else that blocks
 * for a long time on purpose should sit between pause() and resume(). */
namespace Watchdog {

/** Hardware reboot threshold. A frame this slow is a hang, not slow code. */
constexpr uint32_t TIMEOUT_SECONDS = 12;
/** Logged as a stall long before the hardware watchdog would reboot. */
constexpr uint32_t STALL_WARN_MS = 3000;
/** Free heap below this is logged as a warning every monitor tick. */
constexpr uint32_t HEAP_WARN_BYTES = 24 * 1024;
/* A screen may end up this far below where it started without comment --
 * lazily filled caches elsewhere are normal. Beyond it, say so. */
constexpr uint32_t SCREEN_LEAK_WARN_BYTES = 2048;
/* Free space this shattered is worth a warning even when the total looks
 * healthy: the next big allocation is the one that fails. */
constexpr uint8_t FRAGMENTATION_WARN_PCT = 60;

constexpr size_t CONTEXT_MAX = 24;

struct Stats {
    uint32_t loops = 0;          // frames since boot
    uint32_t lastFrameMs = 0;    // duration of the frame most recently fed
    uint32_t lastWorkMs = 0;     // frame time spent working before delay()
    uint32_t maxFrameMs = 0;     // worst frame since boot
    uint32_t maxWorkMs = 0;      // worst work slice since boot
    uint32_t stalls = 0;         // times the loop went quiet past STALL_WARN_MS
    uint32_t freeHeap = 0;
    uint32_t minFreeHeap = 0;    // low water mark since boot
    uint32_t largestBlock = 0;   // biggest allocatable block, i.e. fragmentation
    uint32_t uptimeSeconds = 0;
    uint32_t bootCount = 0;
    bool armed = false;          // hardware watchdog subscribed
};

/** Post-mortem of the run before this one. */
struct LastRun {
    bool valid = false;          // a breadcrumb was found
    bool unclean = false;        // panic / watchdog / brownout reset
    char context[CONTEXT_MAX] = {0};
    uint32_t uptimeSeconds = 0;
    uint32_t maxFrameMs = 0;
    uint32_t minFreeHeap = 0;
    int resetReason = 0;         // esp_reset_reason_t
};

/** Start the monitor task and read back the previous run's breadcrumb. */
void begin();
/** Call once per frame from loop(). Arms the hardware watchdog on first call. */
void feed();
/** Record active work time for the frame that is about to sleep. */
void recordFrameWork(uint32_t workMs);

/** Label the current screen so a crash report says where it happened. */
void setContext(const char* tag);
const char* context();

/** Bracket deliberately long blocking work (calibration, factory reset). */
void pause();
void resume();

/** Scoped pause(), so an early return cannot leave the watchdog disarmed. */
struct Pause {
    Pause() { pause(); }
    ~Pause() { resume(); }
    Pause(const Pause&) = delete;
    Pause& operator=(const Pause&) = delete;
};

/** Runs `erase`, which takes everything the console has stored, and puts the
 *  crash record back behind it: Reset device keeps that and nothing else,
 *  because a console somebody resets for crashing is the one it is for. */
void keepRecordThrough(void (*erase)());

/* Heap accounting for a screen that has just been left.
 *
 * `heapAtEntry` is free heap captured immediately before that screen's
 * begin(). Anything materially below it after end() means the screen kept
 * something, and on a device with no garbage collector and no way to compact
 * the heap, "kept something" repeated a few hundred times is a device that
 * stops allocating. Logged, not fatal -- a one-off dip can be a cache another
 * subsystem filled while the screen happened to be up.
 *
 * Also tracks the worst fragmentation seen, which is the failure free heap
 * alone will not show you: plenty free, no single block big enough. */
void noteScreenLeft(const char* screen, uint32_t heapAtEntry);

/* Heap taken on purpose by something whose life is not any one screen's, said
 * where it is taken (positive bytes) and where it is given back (negative):
 * the card watcher's task, made while the launcher is up and ended by the
 * loop once the launcher has gone, and the heap made once for the console's
 * life -- the watcher's list, the shelf of card games, the data partition's
 * mount. And Wi-Fi's driver, which is put away and brought back under
 * whatever screen is up (WifiHeld.h).
 *
 * The comparison above counts it out, because the screen it happened under
 * did not take it. Without this every return to the launcher logged "left
 * 6520 bytes short": the watcher's stack and control block, still alive when
 * the launcher was left and back a frame later. Only what is said here is
 * counted out, by the bytes it took, so a screen that really keeps something
 * is still named. Safe from any task. */
void heldOutsideScreens(int32_t bytes);

/* Heap borrowed for a moment by a task of its own, how much not known until
 * it is over: a look at the card, which mounts it (WasmFilesEsp32.cpp). Said
 * true before the first byte is taken and false once the last is back; while
 * it is true a screen that is left is not said to be short, because nothing
 * can say whose the bytes are. Only for a stretch that ends by itself, and
 * for one task: it is a flag, not a count. */
void borrowedOutsideScreens(bool on);
/** Free heap as the screen comparison counts it: what is free plus what
 *  heldOutsideScreens() was told is held. A screen's baseline is captured
 *  with this, never with ESP.getFreeHeap(). */
uint32_t screenHeap();

/** 0 = one contiguous free block, 100 = free space entirely shattered. */
uint8_t heapFragmentation();

Stats stats();
const LastRun& lastRun();
const char* resetReasonText(int reason);
/** Dump the previous run and the current state to the serial log. */
void printReport();

}   // namespace Watchdog
