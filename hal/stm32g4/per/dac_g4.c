// hal/stm32g4/per/dac_g4.c

#include "dac.h"

//--------------------------------------------------------------------------------------------- API

// `CH1` on `PA4`, `CH2` on `PA5`
void DAC_Init(bool ch1, bool ch2)
{
  if(!ch1 && !ch2) return;
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_DAC1EN;
  uint32_t moder = GPIOA->MODER;
  uint32_t pupdr = GPIOA->PUPDR;
  if(ch1) {
    moder |= 0x3u << GPIO_MODER_MODE4_Pos;
    pupdr &= ~(0x3u << GPIO_PUPDR_PUPD4_Pos);
  }
  if(ch2) {
    moder |= 0x3u << GPIO_MODER_MODE5_Pos;
    pupdr &= ~(0x3u << GPIO_PUPDR_PUPD5_Pos);
  }
  GPIOA->MODER = moder;
  GPIOA->PUPDR = pupdr;
  RCC->AHB2RSTR |= RCC_AHB2RSTR_DAC1RST;
  RCC->AHB2RSTR &= ~RCC_AHB2RSTR_DAC1RST;
  // The interface keeps up with an AHB clock past 80MHz and past 160MHz only in `HFSEL` modes
  uint32_t hfsel = 0;
  if(SystemCoreClock > 160000000) hfsel = DAC_MCR_HFSEL_1;
  else if(SystemCoreClock > 80000000) hfsel = DAC_MCR_HFSEL_0;
  DAC1->MCR = (DAC1->MCR & ~DAC_MCR_HFSEL) | hfsel;
  DAC_Calib(ch1, ch2);
  DAC1->CR |= (ch1 ? DAC_CR_EN1 : 0) | (ch2 ? DAC_CR_EN2 : 0);
}

//-------------------------------------------------------------------------------------------------
