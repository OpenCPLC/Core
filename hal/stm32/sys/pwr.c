// hal/stm32/sys/pwr.c

#include "pwr.h"
#include "adc.h"

//------------------------------------------------------------------------------------------ Config

// LPTIM1 on LSE undivided: 30.5µs a count, a full turn of the counter in 2s
#define IDLE_COUNT_Hz 32768u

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

// From the first sleep on LPTIM1 counts without a stop, so a sleep is the difference of two
// reads of one counter. Its compare match is the one interrupt it raises.
static void idle_start(void)
{
  IDLE_BUS |= IDLE_BUS_EN;
  RCC->CCIPR |= RCC_CCIPR_LPTIM1SEL; // `11` = LSE
  // Configuration and interrupts only while disabled, the period only while enabled
  LPTIM1->CR = 0;
  LPTIM1->CFGR = 0;
  LPTIM1->IER = LPTIM_IER_CMPMIE;
  LPTIM1->CR = LPTIM_CR_ENABLE;
  LPTIM1->ARR = 0xFFFFu;
  while(!(LPTIM1->ISR & LPTIM_ISR_ARROK));
  LPTIM1->ICR = LPTIM_ICR_ARROKCF;
  LPTIM1->CR = LPTIM_CR_ENABLE | LPTIM_CR_CNTSTRT;
}

// The match flag down, with the pending bit of the vector while nobody uses it
static void idle_clear(void)
{
  LPTIM1->ICR = LPTIM_ICR_CMPMCF;
  if(!NVIC_GetEnableIRQ(IDLE_IRQn)) NVIC_ClearPendingIRQ(IDLE_IRQn);
}

// An enabled interrupt pending in any word of the controller
static bool irq_pending(void)
{
  for(uint8_t i = 0; i < array_len(NVIC->ISPR); i++) {
    if(NVIC->ISPR[i] & NVIC->ISER[i]) return true;
  }
  return false;
}

//--------------------------------------------------------------------------------------------- API

uint32_t PWR_Idle(uint32_t ms, bool stop)
{
  static uint32_t rest; // what the sleeps so far left short of a microsecond [µs/32768]
  if(!(RCC->BDCR & RCC_BDCR_LSERDY) || ms < 2) return 0;
  if(!(IDLE_BUS & IDLE_BUS_EN) || !(LPTIM1->CR & LPTIM_CR_ENABLE)) idle_start();
  uint16_t start = idle_count();
  // Rounded up, so the wake never comes early
  uint32_t counts = (uint32_t)minv(((uint64_t)ms * IDLE_COUNT_Hz + 999u) / 1000u, 0xFFFFu);
  uint16_t target = (uint16_t)(start + counts);
  // `CMP` stays below `ARR`, so a match due at `0xFFFF` comes one count later
  if(target == 0xFFFFu) {
    target = 0;
    counts++;
  }
  LPTIM1->CMP = target;
  while(!(LPTIM1->ISR & LPTIM_ISR_CMPOK));
  LPTIM1->ICR = LPTIM_ICR_CMPOKCF;
  idle_clear();
  IDLE_IMR |= IDLE_LINE;
  uint32_t state = 0;
  if(stop) {
    ADC_Suspend();
    state = PWR_StopEnter();
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
  }
  SCB->SCR |= SCB_SCR_SEVONPEND_Msk;
  // The event register clears first. An interrupt or SysTick already pending, or the match
  // already in, skips the sleep, and one coming later sets the register, so none is lost.
  __SEV();
  __WFE();
  bool pending = irq_pending() || (SCB->ICSR & SCB_ICSR_PENDSTSET_Msk);
  if(!pending && !(LPTIM1->ISR & LPTIM_ISR_CMPM)) __WFE();
  SCB->SCR &= ~(SCB_SCR_SLEEPDEEP_Msk | SCB_SCR_SEVONPEND_Msk);
  if(stop) {
    PWR_StopExit(state);
    ADC_Resume();
  }
  IDLE_IMR &= ~IDLE_LINE;
  // Past the match the counter may turn round before the read, so the time counts from it then
  bool matched = LPTIM1->ISR & LPTIM_ISR_CMPM;
  uint16_t end = idle_count();
  uint32_t passed = matched ? counts + (uint16_t)(end - target) : (uint16_t)(end - start);
  idle_clear();
  uint64_t total = (uint64_t)passed * 1000000u + rest;
  rest = (uint32_t)(total % IDLE_COUNT_Hz);
  return (uint32_t)(total / IDLE_COUNT_Hz);
}

//-------------------------------------------------------------------------------------------------
