// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* TFT_eSPI's own hook, used by env:qemu alone: TFT_eSPI.h includes
 * <tft_setup.h> when the compiler can find one, before it chooses the code
 * for its processor. Only env:qemu puts this folder on the include path.
 *
 * It does two things, and changes nothing else about TFT_eSPI:
 *
 *  - It marks TFT_eSPI's ESP32 processor header as already included, so its
 *    write macros -- which put bytes in the SPI controller's registers --
 *    are never defined, and defines them here to hand each byte to the
 *    panel model in QemuPanel.h. QEMU models no SPI display; it would take
 *    the bytes and show nothing.
 *  - It says the bus is TFT_eSPI's eight-bit parallel one. That is the one
 *    processor branch in TFT_eSPI_ESP32.c whose pushBlock() and
 *    pushPixels() go through the write macros instead of the SPI registers,
 *    so a fill reaches the model as surely as a pixel does. The bus has no
 *    pins to speak of: TFT_eSPI sets the ones named below as outputs once at
 *    start-up and drives nothing through them, and env:qemu's profile leaves
 *    them unused -- they were the panel's SPI lines on the board.
 *
 * Drawing, fonts and rotation are TFT_eSPI's own code, as on the board. What
 * is not the board's: the SPI clock and its timing, and the panel's
 * controller itself, which this model only imitates. */

#ifdef __cplusplus

#define TFT_PARALLEL_8_BIT
#define _TFT_eSPI_ESP32H_

#define TFT_D0 12
#define TFT_D1 12
#define TFT_D2 12
#define TFT_D3 12
#define TFT_D4 12
#define TFT_D5 12
#define TFT_D6 12
#define TFT_D7 12
#define TFT_WR 13
#define TFT_RD 14

#include "QemuPanel.h"

// What TFT_eSPI_ESP32.h would have defined, and the processor code needs.
#define PROCESSOR_ID 0x32
#define CMD_BITS (8 - 1)
#define GPIO_DIR_MASK 0
#define INIT_TFT_DATA_BUS
#define PARALLEL_INIT_TFT_DATA_BUS
#define SET_BUS_WRITE_MODE
#define SET_BUS_READ_MODE
#define DMA_BUSY_CHECK
#define T_CS_L
#define T_CS_H
#define RD_L
#define RD_H
#define DAT8TO32(P) ((uint32_t)P[0] << 8 | P[1] | P[2] << 24 | P[3] << 16)

#define DC_C (GumeQemu::panel.command = true)
#define DC_D (GumeQemu::panel.command = false)
#define CS_L
#define CS_H GumeQemu::flush()
// The parallel pushBlock() repeats a pixel whose two bytes match by strobing
// WR alone; each rising edge latches the byte still on the bus.
#define WR_L
#define WR_H GumeQemu::byte(GumeQemu::panel.last)

#define tft_Write_8(C) GumeQemu::byte(uint8_t(C))
#define tft_Write_8N(C) GumeQemu::byte(uint8_t(C))
#define tft_Write_16(C) GumeQemu::word16(uint16_t(C))
#define tft_Write_16N(C) GumeQemu::word16(uint16_t(C))
#define tft_Write_16S(C) GumeQemu::word16(uint16_t(uint16_t(C) << 8 | uint16_t(C) >> 8))
// As the ESP32's: the 32-bit word goes out least significant byte first.
#define tft_Write_32(C)                                                     \
    (GumeQemu::byte(uint8_t(C)), GumeQemu::byte(uint8_t(uint32_t(C) >> 8)), \
     GumeQemu::byte(uint8_t(uint32_t(C) >> 16)), GumeQemu::byte(uint8_t(uint32_t(C) >> 24)))
#define tft_Write_32C(C, D) (GumeQemu::word16(uint16_t(C)), GumeQemu::word16(uint16_t(D)))
#define tft_Write_32D(C) (GumeQemu::word16(uint16_t(C)), GumeQemu::word16(uint16_t(C)))
// The panel cannot be read back on the board either.
#define tft_Read_8() 0

#endif  // __cplusplus
