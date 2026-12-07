// hal/stm32g4/per/adc_g4.h

#ifndef ADC_G4_H_
#define ADC_G4_H_

#include <stm32g4xx.h>

//-------------------------------------------------------------------------------------------------

// Channels of ADC1, the converter of Core on this family, in LQFP64
typedef enum {
  ADC_IN_PA0 = 1,
  ADC_IN_PA1 = 2,
  ADC_IN_PA2 = 3,
  ADC_IN_PA3 = 4,
  ADC_IN_PB14 = 5,
  ADC_IN_PC0 = 6,
  ADC_IN_PC1 = 7,
  ADC_IN_PC2 = 8,
  ADC_IN_PC3 = 9,
  ADC_IN_PF0 = 10,
  ADC_IN_PB12 = 11,
  ADC_IN_PB1 = 12,
  ADC_IN_PB11 = 14,
  ADC_IN_PB0 = 15,
  ADC_IN_TSEN = 16,
  ADC_IN_VBATEN = 17,
  ADC_IN_VREFEN = 18,
} ADC_IN_t;

// Kernel clock route, zero (`Default`) follows framework clock tree
typedef enum {
  ADC_Clock_Default = 0,  // AHB clock over 4, in step with it, `prescaler` unused
  ADC_Clock_SYSCLK = 1,   // system clock through `prescaler`
  ADC_Clock_PLLP = 2,     // frequency unknown to framework
} ADC_Clock_t;

// Factory calibration, measured at VDDA = 3.0V on this family
#define ADC_CAL_VDDA_mV 3000
#define ADC_VREFINT_CAL (*(const uint16_t *)0x1FFF75AAu)
#define ADC_TS_CAL1     (*(const uint16_t *)0x1FFF75A8u) // temperature sensor at 30 deg C
#define ADC_TS_CAL2     (*(const uint16_t *)0x1FFF75CAu) // temperature sensor at 130 deg C

// Total conversion time in ADC clock cycles (sampling + 12.5)
typedef enum {
  ADC_SamplingTime_15 = 0,
  ADC_SamplingTime_19 = 1,
  ADC_SamplingTime_25 = 2,
  ADC_SamplingTime_37 = 3,
  ADC_SamplingTime_60 = 4,
  ADC_SamplingTime_105 = 5,
  ADC_SamplingTime_260 = 6,
  ADC_SamplingTime_653 = 7,
  ADC_SamplingTime_Max = ADC_SamplingTime_653,
} ADC_SamplingTime_t;

// Regular triggers of ADC1, `TRGO` when no output is named
typedef enum {
  ADC_ExtTrig_TIM1_CC1 = 0,
  ADC_ExtTrig_TIM1_CC2 = 1,
  ADC_ExtTrig_TIM1_CC3 = 2,
  ADC_ExtTrig_TIM2_CC2 = 3,
  ADC_ExtTrig_TIM3 = 4,
  ADC_ExtTrig_TIM4_CC4 = 5,
  ADC_ExtTrig_EXTI11 = 6,
  ADC_ExtTrig_TIM8 = 7,
  ADC_ExtTrig_TIM8_TRGO2 = 8,
  ADC_ExtTrig_TIM1 = 9,
  ADC_ExtTrig_TIM1_TRGO2 = 10,
  ADC_ExtTrig_TIM2 = 11,
  ADC_ExtTrig_TIM4 = 12,
  ADC_ExtTrig_TIM6 = 13,
  ADC_ExtTrig_TIM15 = 14,
  ADC_ExtTrig_TIM3_CC4 = 15,
  ADC_ExtTrig_TIM20 = 16,
  ADC_ExtTrig_TIM20_TRGO2 = 17,
  ADC_ExtTrig_TIM20_CC1 = 18,
  ADC_ExtTrig_TIM20_CC2 = 19,
  ADC_ExtTrig_TIM20_CC3 = 20,
  ADC_ExtTrig_HRTIM_TRG1 = 21,
  ADC_ExtTrig_HRTIM_TRG3 = 22,
  ADC_ExtTrig_HRTIM_TRG5 = 23,
  ADC_ExtTrig_HRTIM_TRG6 = 24,
  ADC_ExtTrig_HRTIM_TRG7 = 25,
  ADC_ExtTrig_HRTIM_TRG8 = 26,
  ADC_ExtTrig_HRTIM_TRG9 = 27,
  ADC_ExtTrig_HRTIM_TRG10 = 28,
  ADC_ExtTrig_LPTIM1 = 29,
  ADC_ExtTrig_TIM7 = 30,
} ADC_ExtTrig_t;

// Sacrificial conversions a record scan of `channel_count` channels can take:
// conversion opening every scan.
#define adc_record_pad_max(channel_count) 1

// Trigger to start of sampling [half kernel cycles]: 2 cycles, as on STM32WB,
// whose converter this one follows; in step with HCLK the delay has no jitter.
#define ADC_TRIGGER_LATENCY_HALF 4

// Sampling takes its programmed time in every conversion on this family
#define adc_first_extra_cycles(sampling_time) 0u

//-------------------------------------------------------------------------------------------------
#endif
