// hal/stm32/per/dac.c

#include "dac.h"
#include "adc.h"

#if defined(DAC1)

//------------------------------------------------------------------------------------------ Config

// Settling of one trim value before `CAL_FLAG` tells its side, `DAC_DELAY_TRIM_US` of ST library
#define DAC_TRIM_us 50

//---------------------------------------------------------------------------------------- Internal

static void trim_set(uint8_t shift, uint32_t trim)
{
  DAC1->CCR = (DAC1->CCR & ~(DAC_CCR_OTRIM1 << shift)) | (trim << shift);
  ADC_Delay_us(DAC_TRIM_us);
}

// `CAL_FLAG` turns from `0` to `1` at the trim that brings the buffer offset to zero:
// a binary search over the five bits finds that step, as the vendor library does.
static void calibrate(uint8_t shift)
{
  DAC1->CR &= ~(DAC_CR_EN1 << shift);
  DAC1->CR |= DAC_CR_CEN1 << shift;
  uint32_t trim = 16;
  for(uint32_t step = 8; step; step >>= 1) {
    trim_set(shift, trim);
    if(DAC1->SR & (DAC_SR_CAL_FLAG1 << shift)) trim -= step;
    else trim += step;
  }
  trim_set(shift, trim);
  if(!(DAC1->SR & (DAC_SR_CAL_FLAG1 << shift)) && trim < 31) trim_set(shift, trim + 1);
  DAC1->CR &= ~(DAC_CR_CEN1 << shift);
}

//--------------------------------------------------------------------------------------------- API

void DAC_Calib(bool ch1, bool ch2)
{
  if(ch1) calibrate(0);
  if(ch2) calibrate(16);
}

//-------------------------------------------------------------------------------------------------
#endif
