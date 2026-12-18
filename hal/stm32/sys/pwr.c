// hal/stm32/sys/pwr.c

#include "pwr.h"
#include "adc.h"

//------------------------------------------------------------------------------------------ Config

// LPTIM1 on LSE undivided: 30.5µs a count, a full turn of the counter in 2s
#define IDLE_COUNT_Hz 32768u

// A count and a tick of 1ms in the unit that holds both whole [ms/4096]
#define IDLE_COUNT 125
#define IDLE_TICK 4096

// LPTIM1 of each family: its bus clock, the EXTI line that carries its match out of Stop,
// and its vector.
#if defined(STM32G0)
  #define IDLE_BUS RCC->APBENR1
  #define IDLE_BUS_EN RCC_APBENR1_LPTIM1EN
  #define IDLE_IMR EXTI->IMR1
  #define IDLE_LINE EXTI_IMR1_IM29
  #define IDLE_IRQn TIM6_DAC_LPTIM1_IRQn
#elif defined(STM32G4)
  #define IDLE_BUS RCC->APB1ENR1
  #define IDLE_BUS_EN RCC_APB1ENR1_LPTIM1EN
  #define IDLE_IMR EXTI->IMR2
  #define IDLE_LINE EXTI_IMR2_IM37
  #define IDLE_IRQn LPTIM1_IRQn
#elif defined(STM32WB)
  #define IDLE_BUS RCC->APB1ENR1
  #define IDLE_BUS_EN RCC_APB1ENR1_LPTIM1EN
  #define IDLE_IMR EXTI->IMR1
  #define IDLE_LINE EXTI_IMR1_IM29
  #define IDLE_IRQn LPTIM1_IRQn
#endif

//---------------------------------------------------------------------------------------- Internal

// The counter runs on LSE, so a read counts only when two in a row agree
static uint16_t idle_count(void)
{
  uint32_t count = LPTIM1->CNT;
  for(uint32_t again = LPTIM1->CNT; again != count; again = LPTIM1->CNT) count = again;
  return (uint16_t)count;
}

// From the first sleep on LPTIM1 counts without a stop,
// so a sleep is the difference of two reads of one counter.
// Its compare match is the one interrupt it raises.
static void idle_start(void)
{
  if((IDLE_BUS & IDLE_BUS_EN) && (LPTIM1->CR & LPTIM_CR_ENABLE)) return;
  IDLE_BUS |= IDLE_BUS_EN;
  RCC->CCIPR |= RCC_CCIPR_LPTIM1SEL; // `11` = LSE
  // Configuration and interrupts only while disabled, the period only while enabled
  LPTIM1->CR = 0;
  LPTIM1->CFGR = 0;
  LPTIM1->IER = LPTIM_IER_CMPMIE;
  LPTIM1->CR = LPTIM_CR_ENABLE;
  LPTIM1->ARR = 0xFFFFu;
  LPTIM1->CMP = 1; // its `CMPOK` lets the first match be set
  while(!(LPTIM1->ISR & LPTIM_ISR_ARROK));
  LPTIM1->ICR = LPTIM_ICR_ARROKCF;
  LPTIM1->CR = LPTIM_CR_ENABLE | LPTIM_CR_CNTSTRT;
}

// Match of LPTIM1 at `target`. A write of `CMP` lands after a few periods of LSE,
// and until then neither the next one nor Stop may come: `false`, to try again.
static bool idle_set(uint16_t target, bool stop)
{
  bool landed = LPTIM1->ISR & LPTIM_ISR_CMPOK;
  if(target == 0xFFFFu) target = 0; // `CMP` stays below `ARR`
  if(LPTIM1->CMP != target) { // the same after an interrupt no thread waits for
    if(!landed) return false;
    LPTIM1->ICR = LPTIM_ICR_CMPOKCF;
    LPTIM1->CMP = target;
    landed = false;
  }
  return landed || !stop;
}

// Sleep until the match of `idle_set` or an event
static void idle_sleep(bool stop)
{
  // The read lets the write land before the pending bit clears, as a line still up sets it again
  LPTIM1->ICR = LPTIM_ICR_CMPMCF;
  (void)LPTIM1->ISR;
  if(!NVIC_GetEnableIRQ(IDLE_IRQn)) NVIC_ClearPendingIRQ(IDLE_IRQn);
  IDLE_IMR |= IDLE_LINE;
  uint32_t state = 0;
  if(stop) {
    ADC_Suspend();
    state = PWR_StopEnter();
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
  }
  __DSB(); // every write lands before the sleep
  __WFE();
  SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
  if(stop) {
    PWR_StopExit(state);
    ADC_Resume();
  }
  IDLE_IMR &= ~IDLE_LINE;
}

// Time from `count` of LPTIM1, read just now, to the next edge of the tick [ms/4096].
// The count alone places the edges, so no error adds up: SysTick only tells which is next.
static int32_t idle_left(uint16_t count, uint32_t period)
{
  uint32_t now = count * IDLE_COUNT;
  uint32_t left = SysTick->VAL;
  if(!left) left = period; // an edge has just come
  // The edge nearest to that of SysTick
  uint32_t edge = (now + left * IDLE_TICK / period + IDLE_TICK / 2) / IDLE_TICK;
  return (int32_t)(edge * IDLE_TICK - now);
}

//--------------------------------------------------------------------------------------------- API

uint32_t PWR_Idle(uint32_t ms, bool stop)
{
  static uint32_t rest; // what the sleeps so far left short of a microsecond [µs/32768]
  if(!(RCC->BDCR & RCC_BDCR_LSERDY) || ms < 2) return 0;
  uint32_t primask = __get_PRIMASK();
  __SEV();
  __WFE(); // clears the event register
  idle_start();
  uint16_t start = idle_count();
  // Rounded up, so the wake never comes early, and under a turn of the counter
  uint32_t counts = (minv(ms, 1900u) * IDLE_COUNT_Hz + 999u) / 1000u;
  // From here on an interrupt behind the mask is an event too, and `WFE` returns on it.
  // One pending by now runs here, and its return is an event as well.
  SCB->SCR |= SCB_SCR_SEVONPEND_Msk;
  __enable_irq();
  while(!idle_set((uint16_t)(start + counts), stop));
  __disable_irq();
  idle_sleep(stop);
  SCB->SCR &= ~SCB_SCR_SEVONPEND_Msk;
  uint16_t passed = (uint16_t)(idle_count() - start);
  __set_PRIMASK(primask);
  uint64_t total = (uint64_t)passed * 1000000u + rest;
  rest = (uint32_t)(total % IDLE_COUNT_Hz);
  return (uint32_t)(total / IDLE_COUNT_Hz);
}

uint32_t PWR_IdleTicks(uint64_t ticks, bool (*Stop)(void))
{
  uint32_t period = SysTick->LOAD + 1; // [cycles]
  if(!(RCC->BDCR & RCC_BDCR_LSERDY) || ticks < 2 || period * 1000u != SystemCoreClock) {
    __WFE();
    __disable_irq();
    return 0;
  }
  idle_start();
  // From here on an interrupt behind the mask is an event too, and `WFE` returns on it
  SCB->SCR |= SCB_SCR_SEVONPEND_Msk;
  __disable_irq();
  SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
  uint16_t from = idle_count();
  int32_t left = idle_left(from, period);
  // Half a turn of the counter at most, rounded up, so the wake never comes before the edge
  uint32_t span = (uint32_t)left + (minv(ticks, 1000u) - 1) * IDLE_TICK;
  bool stop = Stop();
  // An interrupt that pended just before the mask may have raised no event: no sleep then
  bool pending = SCB->ICSR & SCB_ICSR_VECTPENDING_Msk;
  if(!pending && idle_set((uint16_t)(from + span / IDLE_COUNT + 1), stop)) idle_sleep(stop);
  SCB->SCR &= ~SCB_SCR_SEVONPEND_Msk;
  left -= (uint16_t)(idle_count() - from) * IDLE_COUNT;
  int32_t passed = (IDLE_TICK - left) / IDLE_TICK; // edges
  left += passed * IDLE_TICK;
  // SysTick loads the rest of the running tick as it starts, and whole ones from then on.
  // The rest is never so short that it runs out before the second write.
  SysTick->LOAD = (uint32_t)left * period / IDLE_TICK | 63u;
  SysTick->VAL = 0;
  SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
  SysTick->LOAD = period - 1;
  return (uint32_t)passed;
}

//-------------------------------------------------------------------------------------------------
