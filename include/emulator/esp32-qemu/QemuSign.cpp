// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What checking a card game's signature costs an ESP32, and that it works
 * there. On the second serial port:
 *
 *   signature     RFC 6979's own example (A.2.5, "sample") is checked by
 *                 src/wasm/SignCheck.cpp, and then with one bit changed:
 *                 `ok signature 1 0 heap=N left=N stack=N ms=N` -- the two
 *                 answers, the heap one check takes at its most, the heap it
 *                 did not give back, and the stack.
 *   signature range
 *                 r and s of 0 and of the curve's order, and a key that is no
 *                 point of the curve: `ok signature 0 0 0 0 2`, CardSign::Held
 *                 for each.
 *   signature memory N
 *                 the good one with no memory for its Nth allocation, and then
 *                 for none from the Nth on: `ok signature 2 2 of=N`, the two
 *                 answers and how many allocations the last one asked for. 0
 *                 is with all the memory there is, and adds `other=`: which of
 *                 them were not for the limbs of a number, a few among
 *                 thousands, and each in another part of the library with an
 *                 error of its own. One at a time, because the console's loop
 *                 waits for it.
 *
 * QEMU has no card slot, so nothing in this image ever checks one by itself.
 * It runs on a task with the card watcher's stack (WasmFilesEsp32.cpp), since
 * that is where a board does it. Linked into env:qemu alone, like all of this
 * folder. */

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
extern "C" {
#include <esp_mem.h>   // says nothing of C++ itself
}
#include <mbedtls/platform.h>
#include <mbedtls/sha256.h>

#include "QemuFiles.h"

/* src/wasm/SignCheck.h's, which a library outside src/ cannot include. */
namespace CardSign {
enum class Held : uint8_t { No, Yes, CouldNot };
}
namespace SignCheck {
CardSign::Held holds(const uint8_t (&hash)[32], const uint8_t (&point)[65], const uint8_t (&signature)[64]);
}

namespace {

constexpr uint32_t STACK = 6144;      // the card watcher's

const uint8_t POINT[65] = {
    0x04, 0x60, 0xfe, 0xd4, 0xba, 0x25, 0x5a, 0x9d, 0x31, 0xc9, 0x61, 0xeb, 0x74, 0xc6, 0x35, 0x6d, 0x68,
    0xc0, 0x49, 0xb8, 0x92, 0x3b, 0x61, 0xfa, 0x6c, 0xe6, 0x69, 0x62, 0x2e, 0x60, 0xf2, 0x9f, 0xb6, 0x79,
    0x03, 0xfe, 0x10, 0x08, 0xb8, 0xbc, 0x99, 0xa4, 0x1a, 0xe9, 0xe9, 0x56, 0x28, 0xbc, 0x64, 0xf2, 0xf1,
    0xb2, 0x0c, 0x2d, 0x7e, 0x9f, 0x51, 0x77, 0xa3, 0xc2, 0x94, 0xd4, 0x46, 0x22, 0x99};
const uint8_t SIGNATURE[64] = {
    0xef, 0xd4, 0x8b, 0x2a, 0xac, 0xb6, 0xa8, 0xfd, 0x11, 0x40, 0xdd, 0x9c, 0xd4, 0x5e, 0x81, 0xd6,
    0x9d, 0x2c, 0x87, 0x7b, 0x56, 0xaa, 0xf9, 0x91, 0xc3, 0x4d, 0x0e, 0xa8, 0x4e, 0xaf, 0x37, 0x16,
    0xf7, 0xcb, 0x1c, 0x94, 0x2d, 0x65, 0x7c, 0x41, 0xd4, 0x36, 0xc7, 0xa1, 0xb6, 0xe2, 0x9f, 0x65,
    0xf3, 0xe9, 0x00, 0xdb, 0xb9, 0xaf, 0xf4, 0x06, 0x4d, 0xc4, 0xab, 0x2f, 0x84, 0x3a, 0xcd, 0xa8};

struct Run {
    TaskHandle_t asked;
    int good, changed;
    uint32_t lowest, before, after, stack, ms;
    volatile bool watch;
};

/* The heap's own lowest mark is since the start, so another task looks at
 * what is free as often as it can. */
void watcher(void* given) {
    Run& run = *static_cast<Run*>(given);
    while (run.watch) {
        const uint32_t now = heap_caps_get_free_size(MALLOC_CAP_8BIT);
        if (now < run.lowest) run.lowest = now;
    }
    xTaskNotifyGive(run.asked);
    vTaskDelete(nullptr);
}

void check(void* given) {
    Run& run = *static_cast<Run*>(given);
    uint8_t hash[32];
    mbedtls_sha256_ret(reinterpret_cast<const unsigned char*>("sample"), 6, hash, 0);
    run.before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    run.lowest = run.before;
    const uint32_t from = millis();
    run.good = static_cast<int>(SignCheck::holds(hash, POINT, SIGNATURE));
    run.ms = millis() - from;
    hash[31] ^= 1;
    run.changed = static_cast<int>(SignCheck::holds(hash, POINT, SIGNATURE));
    run.after = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    run.stack = STACK - uxTaskGetStackHighWaterMark(nullptr);
    xTaskNotifyGive(run.asked);
    vTaskDelete(nullptr);
}

const uint8_t ORDER[32] = {0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
                           0xff, 0xff, 0xff, 0xff, 0xff, 0xbc, 0xe6, 0xfa, 0xad, 0xa7, 0x17,
                           0x9e, 0x84, 0xf3, 0xb9, 0xca, 0xc2, 0xfc, 0x63, 0x25, 0x51};

struct More {
    TaskHandle_t asked;
    long at;    // the allocation that fails; below 0, the ranges
    char answer[200];
};

uint32_t others[24];
uint8_t otherCount;
uint32_t allocations, failFrom, failUpTo;

void* counted(size_t n, size_t size) {
    ++allocations;
    if (size != sizeof(uint32_t) && otherCount < sizeof(others) / sizeof(others[0])) others[otherCount++] = allocations;
    if (allocations >= failFrom && allocations <= failUpTo) return nullptr;
    return heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}

int ask(const uint8_t (&point)[65], const uint8_t (&signature)[64]) {
    uint8_t hash[32];
    mbedtls_sha256_ret(reinterpret_cast<const unsigned char*>("sample"), 6, hash, 0);
    return static_cast<int>(SignCheck::holds(hash, point, signature));
}

void more(void* given) {
    More& run = *static_cast<More*>(given);
    if (run.at < 0) {
        int said[5];
        uint8_t wrong[64];
        for (uint8_t i = 0; i < 4; ++i) {    // r, s as nought, then as the order
            memcpy(wrong, SIGNATURE, sizeof(wrong));
            uint8_t* const half = wrong + (i % 2 ? 32 : 0);
            if (i < 2) memset(half, 0, 32);
            else memcpy(half, ORDER, 32);
            said[i] = ask(POINT, wrong);
        }
        uint8_t broken[65];
        memcpy(broken, POINT, sizeof(broken));
        broken[64] ^= 1;
        said[4] = ask(broken, SIGNATURE);
        snprintf(run.answer, sizeof(run.answer), "ok signature %d %d %d %d %d", said[0], said[1], said[2], said[3],
                 said[4]);
    } else {
        mbedtls_platform_set_calloc_free(counted, heap_caps_free);
        int said[2];
        for (const bool on : {false, true}) {
            allocations = otherCount = 0;
            failFrom = run.at == 0 ? UINT32_MAX : static_cast<uint32_t>(run.at);
            failUpTo = on ? UINT32_MAX - 1 : failFrom;
            if (run.at == 0) failUpTo = 0;
            said[on] = ask(POINT, SIGNATURE);
        }
        mbedtls_platform_set_calloc_free(esp_mbedtls_mem_calloc, esp_mbedtls_mem_free);
        snprintf(run.answer, sizeof(run.answer), "ok signature %d %d of=%lu", said[0], said[1],
                 static_cast<unsigned long>(allocations));
        for (uint8_t i = 0; run.at == 0 && i < otherCount; ++i) {
            const size_t n = strlen(run.answer);
            snprintf(run.answer + n, sizeof(run.answer) - n, "%s%lu", i ? "," : " other=",
                     static_cast<unsigned long>(others[i]));
        }
    }
    xTaskNotifyGive(run.asked);
    vTaskDelete(nullptr);
}

bool startMore(long at, void (*say)(const char*)) {
    static More run;
    run = More();
    run.at = at;
    run.asked = xTaskGetCurrentTaskHandle();
    if (xTaskCreatePinnedToCore(more, "qemu-sign", STACK, &run, 1, nullptr, xPortGetCoreID()) != pdPASS) {
        say("err signature: no memory for a task");
        return true;
    }
    ulTaskNotifyTake(pdFALSE, portMAX_DELAY);
    say(run.answer);
    return true;
}

}  // namespace

bool GumeQemu::signCommand(const char* line, void (*say)(const char*)) {
    if (strcmp(line, "signature range") == 0) return startMore(-1, say);
    if (strncmp(line, "signature memory ", 17) == 0) return startMore(atol(line + 17), say);
    if (strcmp(line, "signature") != 0) return false;
    static Run run;
    run = Run();
    run.asked = xTaskGetCurrentTaskHandle();
    run.watch = true;
    run.lowest = UINT32_MAX;
    /* The watcher on the other core, the check where a board's is. */
    const BaseType_t here = xPortGetCoreID();
    if (xTaskCreatePinnedToCore(watcher, "qemu-watch", 2048, &run, 1, nullptr, 1 - here) != pdPASS ||
        xTaskCreatePinnedToCore(check, "qemu-sign", STACK, &run, 1, nullptr, here) != pdPASS) {
        run.watch = false;
        say("err signature: no memory for a task");
        return true;
    }
    ulTaskNotifyTake(pdFALSE, portMAX_DELAY);
    run.watch = false;
    ulTaskNotifyTake(pdFALSE, portMAX_DELAY);
    char answer[96];
    snprintf(answer, sizeof(answer), "ok signature %d %d heap=%lu left=%ld stack=%lu ms=%lu", run.good, run.changed,
             static_cast<unsigned long>(run.before - run.lowest), static_cast<long>(run.before - run.after),
             static_cast<unsigned long>(run.stack), static_cast<unsigned long>(run.ms));
    say(answer);
    return true;
}
