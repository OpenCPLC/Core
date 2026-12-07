// .tests/g474/test_clock.c

/**
 * Clock of STM32G4: the PLL from the crystal and from HSI16 measured against the LSE crystal,
 * PLL limits refused and every recipe of `pwr.h` returning its clock.
 * A case that leaves 170MHz returns to the crystal PLL before its first check,
 * since the console baud and the system tick are set for it.
 */
#include <test.h>
#include <vrts.h>
#include <sys.h>
#include <rtc.h>
#include <pwr.h>
#include <dbg.h>

#include "tests.h"

//---------------------------------------------------------------------------------------- Internal

// Crystal PLL of `main`, the clock every case returns to
static uint32_t clock_back(void) { return RCC_SetPLL(24000000, 6, 85, 2); }

// Next step of the RTC subsecond counter, an edge to start or stop a measurement on
static uint64_t rtc_edge(void)
{
  uint64_t start = RTC_TimestampMs();
  uint64_t now;
  while((now = RTC_TimestampMs()) == start);
  return now;
}

// Real core clock over `SystemCoreClock`: system tick against the LSE crystal over `window_ms`
static double clock_ratio(uint32_t window_ms)
{
  uint64_t rtc_0 = rtc_edge();
  uint64_t tick_0 = tick_now();
  delay(window_ms);
  uint64_t rtc_1 = rtc_edge();
  uint64_t tick_1 = tick_now();
  return (double)(tick_1 - tick_0) * SYS_BASETIME_ms / (double)(rtc_1 - rtc_0);
}

//------------------------------------------------------------------------------------------- Cases

// The RTC counts 1/256s, so 8s of window resolve the ratio to 0.05%
static void crystal_pll_runs_170MHz(void)
{
  TEST_Equal(SystemCoreClock, 170000000u, "clock of main");
  TEST_Near(clock_ratio(8000), 1.0, 0.001, "tick over LSE at the crystal PLL");
}

static void hsi16_pll_runs_170MHz(void)
{
  DBG_Flush();
  uint32_t hsi_Hz = RCC_170MHz();
  double ratio = clock_ratio(8000);
  uint32_t back_Hz = clock_back();
  TEST_Equal(hsi_Hz, 170000000u, "PLL from HSI16");
  TEST_Equal(back_Hz, 170000000u, "back on the crystal");
  TEST_Near(ratio, 1.0, 0.02, "tick over LSE at the HSI16 PLL, HSI16 within its datasheet");
}

static void pll_refuses_out_of_limits(void)
{
  uint32_t before_Hz = SystemCoreClock;
  TEST_Equal(RCC_SetPLL(0, 4, 85, 3), 0u, "odd output divider");
  TEST_Equal(RCC_SetPLL(0, 4, 90, 2), 0u, "180MHz past the top of the family");
  TEST_Equal(RCC_SetPLL(0, 1, 40, 2), 0u, "VCO 640MHz past 344MHz");
  TEST_Equal(RCC_SetPLL(0, 4, 20, 2), 0u, "VCO 80MHz under 96MHz");
  TEST_Equal(RCC_SetPLL(0, 8, 64, 2), 0u, "PLL input 2MHz under 2.66MHz");
  TEST_Equal(RCC_SetPLL(3000000, 1, 85, 2), 0u, "crystal under 4MHz");
  TEST_Equal(SystemCoreClock, before_Hz, "clock left as it was");
}

static void recipes_return_their_clock(void)
{
  DBG_Flush();
  uint32_t clock_2_Hz = RCC_2MHz();
  uint32_t clock_16_Hz = RCC_16MHz();
  uint32_t clock_48_Hz = RCC_48MHz();
  uint32_t clock_64_Hz = RCC_64MHz();
  uint32_t reset_Hz = RCC_ResetClock();
  uint32_t boot_Hz = RCC_BootClock();
  uint32_t back_Hz = clock_back();
  TEST_Equal(clock_2_Hz, 2000000u, "RCC_2MHz");
  TEST_Equal(clock_16_Hz, 16000000u, "RCC_16MHz");
  TEST_Equal(clock_48_Hz, 48000000u, "RCC_48MHz");
  TEST_Equal(clock_64_Hz, 64000000u, "RCC_64MHz");
  TEST_Equal(reset_Hz, 16000000u, "RCC_ResetClock");
  TEST_Equal(boot_Hz, 170000000u, "RCC_BootClock");
  TEST_Equal(back_Hz, 170000000u, "back on the crystal");
  TEST_Near(clock_ratio(2000), 1.0, 0.003, "tick over LSE after the round");
}

void cases_clock(void)
{
  TEST(crystal_pll_runs_170MHz);
  TEST(hsi16_pll_runs_170MHz);
  TEST(pll_refuses_out_of_limits);
  TEST(recipes_return_their_clock);
}
