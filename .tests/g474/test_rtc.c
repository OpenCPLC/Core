// .tests/g474/test_rtc.c

/**
 * RTC of STM32G4 on the LSE crystal: calendar seconds, alarm and wakeup timer on their
 * EXTI lines 17 and 20, and backup registers in `TAMP`.
 */
#include <test.h>
#include <vrts.h>
#include <rtc.h>
#include <pwr.h>

#include "tests.h"

//---------------------------------------------------------------------------------------- Internal

static bool alarm_a(void *arg)
{
  unused(arg);
  return RTC_Event(RTC_Alarm_A);
}

static bool wakeup(void *arg)
{
  unused(arg);
  return RTC_EventWakeupTimer();
}

//------------------------------------------------------------------------------------------- Cases

static void calendar_counts_seconds(void)
{
  TEST_Check(RtcInit, "RTC on the LSE crystal");
  TEST_Equal(RTC_SetTimestamp(1767225600), OK, "2026-01-01 00:00:00");
  uint64_t start = RTC_Timestamp();
  delay(3000);
  TEST_Near((double)(RTC_Timestamp() - start), 3.0, 1.0, "seconds over 3000ms of the tick");
}

static void alarm_rings_on_time(void)
{
  RTC_AlarmIntervalEnable(RTC_Alarm_A, 2);
  uint64_t start_ms = RTC_TimestampMs();
  bool late = timeout(4000, alarm_a, NULL);
  uint32_t span_ms = (uint32_t)(RTC_TimestampMs() - start_ms);
  RTC_AlarmDisable(RTC_Alarm_A);
  TEST_Check(!late, "alarm A within 4s");
  TEST_Check(span_ms >= 1000 && span_ms <= 3000, "alarm A after %u ms of 2s", span_ms);
}

static void wakeup_timer_rings_on_time(void)
{
  RTC_WakeupTimerEnable(1);
  bool late = timeout(3000, wakeup, NULL);
  RTC_WakeupTimerDisable();
  TEST_Check(!late, "wakeup timer within 3s");
}

static void backup_registers_keep_values(void)
{
  BKPR_Write(BKPR_3, 0xA5A55A5Au);
  BKPR_Write(BKPR_4, 0x0123ABCDu);
  TEST_Equal(BKPR_Read(BKPR_3), 0xA5A55A5Au, "backup register 3");
  TEST_Equal(BKPR_Read(BKPR_4), 0x0123ABCDu, "backup register 4");
}

void cases_rtc(void)
{
  TEST(calendar_counts_seconds);
  TEST(alarm_rings_on_time);
  TEST(wakeup_timer_rings_on_time);
  TEST(backup_registers_keep_values);
}
