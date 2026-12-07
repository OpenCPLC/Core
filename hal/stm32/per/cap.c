// hal/stm32/per/cap.c

#include "cap.h"

//---------------------------------------------------------------------------------------- Internal

// Reading the capture clears its flag, so only an overcapture is cleared by a write:
// a write of the capture flag would drop an edge latched after the read.
static void CAP_ISR(void *arg)
{
  CAP_t *cap = arg;
  uint32_t sr = cap->reg->SR;
  for(TIM_Channel_t ch = TIM_CH1; ch <= TIM_CH4; ch++) {
    if(!cap->channel[ch] || !(sr & (TIM_SR_CC1IF << ch))) continue;
    cap->_time[ch] = (&cap->reg->CCR1)[ch];
    uint32_t over = TIM_SR_CC1OF << ch;
    if(sr & over) {
      cap->reg->SR = ~over;
      cap->_overcaptures[ch]++;
    }
    if(cap->Callback) cap->Callback(cap->callback_arg, ch);
  }
}

//--------------------------------------------------------------------------------------------- API

void CAP_Init(CAP_t *cap)
{
  RCC_EnableTIM(cap->reg);
  // `CKD` at `0`: the filters sample the undivided timer clock
  cap->reg->CR1 = 0;
  cap->reg->PSC = 0;
  cap->reg->ARR = TIM_Is32bit(cap->reg) ? 0xFFFFFFFFu : 0xFFFFu;
  // A channel takes its mode with its capture off, two channels share a `CCMR` register
  cap->reg->CCER = 0;
  uint32_t ccmr[2] = { 0, 0 };
  uint32_t ccer = 0;
  uint32_t dier = 0;
  for(TIM_Channel_t ch = TIM_CH1; ch <= TIM_CH4; ch++) {
    cap->_time[ch] = 0;
    cap->_overcaptures[ch] = 0;
    if(!cap->channel[ch]) continue;
    GPIO_InitAlternate(&TIM_CHx_MAP[cap->channel[ch]], false);
    uint32_t mode = TIM_CCMR1_CC1S_0 | ((uint32_t)cap->filter[ch] << TIM_CCMR1_IC1F_Pos);
    ccmr[ch / 2] |= mode << (8 * (ch % 2));
    uint32_t edge = 0;
    if(cap->edge[ch] == CAP_Edge_Both) edge = TIM_CCER_CC1P | TIM_CCER_CC1NP;
    else if(cap->edge[ch] == CAP_Edge_Falling) edge = TIM_CCER_CC1P;
    ccer |= (TIM_CCER_CC1E | edge) << (4 * ch);
    dier |= TIM_DIER_CC1IE << ch;
  }
  cap->reg->CCMR1 = ccmr[0];
  cap->reg->CCMR2 = ccmr[1];
  cap->reg->CCER = ccer;
  cap->reg->EGR = TIM_EGR_UG;
  cap->reg->SR = 0;
  cap->reg->DIER = dier;
  IRQ_EnableTIM(cap->reg, cap->irq_priority, CAP_ISR, cap);
  cap->reg->CR1 |= TIM_CR1_CEN;
}

bool CAP_Level(const CAP_t *cap, TIM_Channel_t channel)
{
  const GPIO_Map_t *map = &TIM_CHx_MAP[cap->channel[channel]];
  GPIO_t line = { .port = map->port, .pin = map->pin };
  return GPIO_In(&line);
}

//-------------------------------------------------------------------------------------------------
