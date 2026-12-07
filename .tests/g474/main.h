// .tests/g474/main.h

/**
 * @name  Project: .tests/g474
 * @brief Test of Core for STM32G474 behind the bootloader of Core:
 *        CI builds every file the chip pulls in, the bootloader with it,
 *        and NUCLEO-G474RE runs the cases of `test_*.c` from the console.
 * @date  2026-11-25
 */
#ifndef MAIN_H_
#define MAIN_H_

#include <xdef.h>

#include "boot.h"

#define PRO_BOARD_None
#define PRO_CHIP_STM32G474
#define PRO_PLC false
#define PRO_FLASH_kB 512
#define PRO_RAM_kB 128
#define PRO_OPT_LEVEL "Og"

#endif

// Framework settings this project overrides, applied on every include
#define LOG_LEVEL LOG_LEVEL_INF
#define SYS_CLOCK_FREQ 170000000
#define VRTS_THREAD_LIMIT 4
#define CMD_BOOT ON
