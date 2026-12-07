// .tests/g474/test_sleep.c

/**
 * Low-power modes of STM32G4 against the RTC.
 * Stop 1 ends on the wakeup timer, and `PWR_Sleep` brings the crystal PLL back after it.
 * The sleeps of `PWR_Idle` add up to the time the RTC counts over them.
 */
#include <test.h>
#include <vrts.h>
#include <rtc.h>
#include <pwr.h>
#include <dbg.h>

#include "tests.h"

//------------------------------------------------------------------------------------------- Cases

static void stop1_wakes_on_the_rtc(void)
{
  DBG_Flush();
  RTC_WakeupTimerEnable(1);
  uint64_t start_ms = RTC_TimestampMs();
  PWR_Sleep(PWR_SleepMode_Stop1);
  bool pll = (RCC->CFGR & RCC_CFGR_SWS) == RCC_CFGR_SWS; // `11` = PLL
  bool crystal = RCC->CR & RCC_CR_HSERDY;
  uint32_t span_ms = (uint32_t)(RTC_TimestampMs() - start_ms);
  bool woken = RTC_EventWakeupTimer();
  RTC_WakeupTimerDisable();
  TEST_Check(pll, "PLL drives the system clock after the wakeup");
  TEST_Check(crystal, "crystal running after the wakeup");
  TEST_Check(woken, "woken by the wakeup timer");
  TEST_Check(span_ms >= 500 && span_ms <= 2500, "Stop 1 for %u ms of 1s", span_ms);
}

// The sleeps of `PWR_Idle` add up to the time the RTC counts over them, as the tick-less mode
// of VRTS needs: it stops the system tick and takes what the sleeps return instead.
static void idle_adds_up_to_the_rtc(void)
{
  DBG_Flush();
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk; // a tick left pending would cut every sleep short
  (void)PWR_Idle(5, false); // the first call starts the counter
  uint64_t start_ms = RTC_TimestampMs();
  uint64_t slept_us = 0;
  for(uint16_t i = 0; i < 400; i++) slept_us += PWR_Idle(5, false);
  uint32_t span_ms = (uint32_t)(RTC_TimestampMs() - start_ms);
  SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
  __set_PRIMASK(primask);
  uint32_t slept_ms = (uint32_t)(slept_us / 1000);
  uint32_t gap_ms = span_ms > slept_ms ? span_ms - slept_ms : slept_ms - span_ms;
  TEST_Check(span_ms >= 1900, "400 sleeps of 5ms in %u ms", span_ms);
  TEST_Check(gap_ms <= 5, "%u ms asleep of %u ms on the RTC", slept_ms, span_ms);
}

void cases_sleep(void)
{
  TEST(stop1_wakes_on_the_rtc);
  TEST(idle_adds_up_to_the_rtc);
}
