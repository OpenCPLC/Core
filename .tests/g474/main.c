// .tests/g474/main.c

/**
 * Tests of the STM32G4 modules of Core on NUCLEO-G474RE, run from the console on the VCP:
 * `test` runs every group, `test <group>` one of them, each group ends with its count line.
 * Jumpers on the Morpho headers: PB4 to PA0, PB10 and PA1 (PWM of TIM3 into the captures
 * of TIM2 and TIM5), PA9 to PA10 (USART1 loop) and PB5 to PB6 (EXTI6).
 * The clock comes from the 24MHz crystal of the board.
 * Left to hand, since they end in a reset or write option bytes:
 * `IWDG_Init_ms(500)` with no refresh resets, and `IWDG_WasReset` reads `true` after it;
 * `BOR_SetLevel(BOR_Level_2V8)` resets, and `BOR_GetLevel` reads the level back;
 * `FLASH_Protect(255, 255)` makes `FLASH_Erase(255)` give `ERR` until STM32CubeProgrammer
 * lifts the area. The silicon revision of `DBGMCU_IDCODE` and `DBANK` of the option bytes
 * tell which errata of ES0430 and which page layout the board has.
 */
#include <string.h>

#include <vrts.h>
#include <sys.h>
#include <rtc.h>
#include <cmd.h>
#include <dbg.h>
#include <log.h>
#include <test.h>

#include "tests.h"
#include "main.h"

//----------------------------------------------------------------------------------------- Console

// USART2 on PA2 and PA3, the VCP of the board
static UART_t console = {
  .reg = USART2,
  .tx = UART2_TX_PA2,
  .rx = UART2_RX_PA3,
  .dma = DMA_CH4,
  .irq_priority = IRQ_Priority_Low,
  .UART_115200
};

//------------------------------------------------------------------------------------------- Tests

static const struct {
  const char *name;
  void (*Cases)(void);
} GROUPS[] = {
  { "clock", cases_clock },
  { "vrts",  cases_vrts  },
  { "uart",  cases_uart  },
  { "exti",  cases_exti  },
  { "cap",   cases_cap   },
  { "crc",   cases_crc   },
  { "rtc",   cases_rtc   },
  { "flash", cases_flash },
  { "sleep", cases_sleep },
  { "adc",   cases_adc   },
  { "rng",   cases_rng   },
};

// Command `test [group]`: every group, or the one named
static void cmd_test(char **argv, uint16_t argc)
{
  uint32_t misses = 0;
  bool found = false;
  for(uint8_t i = 0; i < array_len(GROUPS); i++) {
    if(argc > 1 && strcmp(argv[1], GROUPS[i].name)) continue;
    found = true;
    print("Group %s\n", GROUPS[i].name);
    misses += TEST_Suite(GROUPS[i].Cases);
  }
  if(!found) print("No group %s\n", argv[1]);
  else print("%s\n", misses ? "FAIL" : "PASS");
}

//-------------------------------------------------------------------------------------------- Main

stack(stack_dbg, 1024);
stack(stack_noise, 256);

int main(void)
{
  // Crystal of the board: 24MHz / 6 × 85 / 2, the clock the tests measure
  RCC_SetPLL(24000000, 6, 85, 2);
  systick_init(SYS_BASETIME_ms);
  heap_init();
  (void)RTC_Init();
  DBG_Init(&console);
  CMD_AddCommand("test", cmd_test);
  LOG_Info("Build %s %s, clock %uHz", __DATE__, __TIME__, SystemCoreClock);
  thread(DBG_Loop, stack_dbg);
  thread(tests_fpu_noise, stack_noise);
  vrts_init(); // never returns
  while(1);
}
