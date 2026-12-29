// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/WasmStack.h"

#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "hal/Watchdog.h"
#include "wasm/WasmDepth.h"

/* wasm3's, put there by tools/wasm3_patch.py. */
extern "C" const char* m3_BrainoStackFloor;

/* A task of its own, rather than ESP-IDF's esp_execute_shared_stack_function()
 * on the loop task: with that, the overflow check named loopTask whichever
 * stack had run out, and nothing could say how deep the interpreter went.
 * A task has its own check and its own high-water mark. The loop hands it a
 * call and waits for it, so the two never run at once, and everything the
 * call touches -- the panel, the log -- is touched by one of them at a time. */
namespace {

/* Owned here: taken by reserve(), given back by release(), which WasmApp
 * calls from end(). The one heap block this spike keeps for the life of an
 * app, and it has to be: a static stack would cost every image its size in
 * DRAM, which has about 1.5 KB to spare. */
StackType_t* stack_ = nullptr;
uint32_t bytes_ = 0;
StaticTask_t tcb_;
TaskHandle_t task_ = nullptr;
TaskHandle_t caller_ = nullptr;
void (*job_)() = nullptr;
void (*back_)() = nullptr;   // what onConsole() hands back to the loop
void (*card_)() = nullptr;   // what onCard() runs between two looks at the watchdog

/* What the interpreter's task tells the loop: the call is done, or it wants
 * something run on the loop's stack first. */
constexpr uint32_t DONE = 1;
constexpr uint32_t CALL_BACK = 2;

void taskMain(void*) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        job_();
        xTaskNotify(caller_, DONE, eSetValueWithOverwrite);
    }
}

}  // namespace

namespace WasmStack {

uint32_t reserve(uint32_t bytes) {
    release();
    bytes &= ~15u;
    stack_ = static_cast<StackType_t*>(heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (!stack_) return 0;
    /* The loop's priority and core, so handing a call over changes nothing
     * about what else gets to run meanwhile. */
    task_ = xTaskCreateStaticPinnedToCore(taskMain, "wasm", bytes, nullptr, uxTaskPriorityGet(nullptr),
                                          stack_, &tcb_, xPortGetCoreID());
    if (!task_) {
        heap_caps_free(stack_);
        stack_ = nullptr;
        return 0;
    }
    bytes_ = bytes;
    m3_BrainoStackFloor = reinterpret_cast<const char*>(stack_) + WasmDepth::KEEP_BACK;
    return bytes_;
}

bool needed() { return true; }

void release() {
    if (task_) vTaskDelete(task_);   // blocked in ulTaskNotifyTake: never mid-call
    task_ = nullptr;
    if (stack_) heap_caps_free(stack_);
    stack_ = nullptr;
    bytes_ = 0;
    m3_BrainoStackFloor = nullptr;
}

void run(void (*fn)()) {
    if (!task_) {
        fn();
        return;
    }
    job_ = fn;
    caller_ = xTaskGetCurrentTaskHandle();
    xTaskNotifyGive(task_);
    for (;;) {
        uint32_t what = 0;
        xTaskNotifyWait(0, 0xFFFFFFFFu, &what, portMAX_DELAY);
        if (what != CALL_BACK) break;
        back_();
        xTaskNotifyGive(task_);
    }
}

void onConsole(void (*fn)()) {
    if (!task_ || xTaskGetCurrentTaskHandle() != task_) {
        fn();
        return;
    }
    back_ = fn;
    xTaskNotify(caller_, CALL_BACK, eSetValueWithOverwrite);
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
}

/* Ending a pause starts the watchdog's twelve seconds again (Watchdog.h).
 * On the loop's own task, which is the one it watches. */
void onCard(void (*fn)()) {
    card_ = fn;
    onConsole([] {
        { Watchdog::Pause again; }
        card_();
        { Watchdog::Pause again; }
    });
}

uint32_t left() {
    const char* here = static_cast<const char*>(__builtin_frame_address(0));
    return static_cast<uint32_t>(here - reinterpret_cast<const char*>(stack_));
}

uint32_t untouched() {
    return task_ ? static_cast<uint32_t>(uxTaskGetStackHighWaterMark(task_)) : 0;
}

}  // namespace WasmStack

#endif  // GUME_CARD_GAMES
