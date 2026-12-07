// .tests/g474/test_adc.c

/**
 * ADC1 on its internal sources, with no wiring: VDDA from VREFINT against its factory value
 * and the junction temperature from the two calibration points of the sensor.
 */
#include <adc.h>
#include <test.h>

#include "tests.h"

static ADC_t adc = { .irq_priority = IRQ_Priority_Medium };

static void calibration_ends_free(void)
{
  ADC_Init(&adc);
  TEST_Check(ADC_IsFree(&adc), "converter free after `ADC_Init`");
}

// Nucleo-G474RE feeds VDDA from its 3.3V rail
static void vdda_reads_the_board_supply(void)
{
  TEST_Near((double)ADC_Vdda_mV(&adc), 3300.0, 150.0, "VDDA of the board");
}

static void temperature_reads_a_room(void)
{
  TEST_Near((double)ADC_Temperature_C(&adc), 35.0, 25.0, "junction near the room");
}

void cases_adc(void)
{
  TEST(calibration_ends_free);
  TEST(vdda_reads_the_board_supply);
  TEST(temperature_reads_a_room);
}
