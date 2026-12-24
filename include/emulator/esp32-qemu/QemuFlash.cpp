// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* env:qemu's flash guard: a flash operation that, in Espressif's QEMU, does
 * not stop the other core or switch the cache off.
 *
 * On a board, ESP-IDF cannot read or write the flash while code runs out of
 * it, so every operation -- each NVS read among them -- goes through
 * spi_flash_disable_interrupts_caches_and_other_cpu(): it parks the other
 * core in spi_flash_op_block_func() by an inter-processor call, busy-waits
 * until it is parked, and turns both cores' flash caches off; the matching
 * enable turns them back on. That takes microseconds on the chip.
 *
 * In the pinned QEMU (tools/esp32_qemu.py) it takes most of a screen change.
 * Turning a cache back on calls memory_region_flush_rom_device() over the
 * whole cached region (hw/misc/esp32_dport.c, esp32_cache_state_update), so
 * QEMU throws away its translation of every instruction the firmware runs
 * from flash and translates it again; and the busy-wait for the other core
 * waits for QEMU to schedule that core at all. The administrator's launcher
 * took 3.1 to 3.9 s to open, past the watchdog's stall line; sampled with
 * QMP through it, core 0 was in spi_flash_op_block_func for a third of the
 * samples and core 1 mostly in the cache's disable and restore and the NVS
 * lookups around them.
 *
 * Here the guard keeps what makes a flash operation safe in QEMU and drops
 * what is only a board's necessity: it takes the flash-operation lock (one
 * operation at a time, as on a board) and suspends the scheduler on this
 * core for its length, and the cache stays on. QEMU's cache reads the flash
 * image directly, never through the SPI controller the operation drives, so
 * nothing is read half-written; a mapping (flash_mmap.c) still reaches it,
 * because spi_flash_mmap_pages() flushes the cache after changing the MMU
 * table and QEMU rereads the changed pages on a flush.
 *
 * Before the scheduler starts there is nothing to suspend, and the cache
 * stays on there too. The original ran then until issue 112, and could stop
 * the start: ESP-IDF lets core 1 go (call_start_cpu1) and then reads the
 * flash on core 0, turning both caches off, while core 1 has still to fetch
 * its start function's address from a table in the flash. That order is
 * ESP-IDF's own, on a board as well as here, and not a fault of the emulator:
 * nothing makes core 0 wait, and on the chip only timing keeps the two apart,
 * core 1 being there about a tenth of a millisecond later. In QEMU each core
 * is a thread of the host's, and on a busy one core 1 came later still, read
 * 0xbaadbaad with the cache off, and panicked "Cache disabled but cached
 * memory region accessed" before the app's first line.
 *
 * Linked into env:qemu alone, with -Wl,--wrap for each function this file
 * defines a __wrap_ of (platformio.ini); tools/check_platforms.py --elf fails
 * on a product image that carries a __wrap_spi_flash symbol. */

#include <esp_attr.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

extern "C" {

void spi_flash_op_lock(void);
void spi_flash_op_unlock(void);

namespace {
// Whether the operation in progress suspended the scheduler, so its end
// resumes it. Written only with the flash-operation lock held.
bool suspended = false;
}

void IRAM_ATTR __wrap_spi_flash_disable_interrupts_caches_and_other_cpu(void) {
    spi_flash_op_lock();
    suspended = xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED;
    if (suspended) vTaskSuspendAll();
}

void IRAM_ATTR __wrap_spi_flash_enable_interrupts_caches_and_other_cpu(void) {
    if (suspended) {
        suspended = false;
        xTaskResumeAll();
    }
    spi_flash_op_unlock();
}

}  // extern "C"
