// hal/stm32wb/sys/pwr_wb.c

#include "pwr.h"

#include "adc.h"
#include "flash.h"
#include "hsem_wb.h"

//--------------------------------------------------------------------------------------- Constants

#define IWDG_KEY_REFRESH 0xAAAAu
#define IWDG_KEY_ACCESS  0x5555u
#define IWDG_KEY_START   0xCCCCu

// System clock source, the `SW` and `SWS` fields
#define RCC_SW_MSI 0u
#define RCC_SW_HSI 1u
#define RCC_SW_HSE 2u
#define RCC_SW_PLL 3u

// PLL source, the `PLLSRC` field
#define RCC_PLLSRC_NONE 0u
#define RCC_PLLSRC_MSI  1u
#define RCC_PLLSRC_HSI  2u
#define RCC_PLLSRC_HSE  3u

// Rounds of the `HSERDY` poll, about 0.5s at MSI 4MHz: the crystal starts in a few milliseconds
#define RCC_HSE_START_LOOPS 0x80000u

//------------------------------------------------------------------------------- RCC: Clock Enable

void RCC_EnableTIM(TIM_TypeDef *tim)
{
  switch((uint32_t)tim) {
    case (uint32_t)TIM1:   RCC->APB2ENR  |= RCC_APB2ENR_TIM1EN; break;
    case (uint32_t)TIM2:   RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN; break;
    case (uint32_t)TIM16:  RCC->APB2ENR  |= RCC_APB2ENR_TIM16EN; break;
    case (uint32_t)TIM17:  RCC->APB2ENR  |= RCC_APB2ENR_TIM17EN; break;
    case (uint32_t)LPTIM1: RCC->APB1ENR1 |= RCC_APB1ENR1_LPTIM1EN; break;
    case (uint32_t)LPTIM2: RCC->APB1ENR2 |= RCC_APB1ENR2_LPTIM2EN; break;
    default: break;
  }
}

void RCC_EnableGPIO(GPIO_TypeDef *gpio)
{
  switch((uint32_t)gpio) {
    case (uint32_t)GPIOA: RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN; break;
    case (uint32_t)GPIOB: RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN; break;
    case (uint32_t)GPIOC: RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN; break;
    case (uint32_t)GPIOD: RCC->AHB2ENR |= RCC_AHB2ENR_GPIODEN; break;
    case (uint32_t)GPIOE: RCC->AHB2ENR |= RCC_AHB2ENR_GPIOEEN; break;
    case (uint32_t)GPIOH: RCC->AHB2ENR |= RCC_AHB2ENR_GPIOHEN; break;
    default: break;
  }
}

void RCC_EnableUART(USART_TypeDef *uart)
{
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  RCC->APB2ENR  |= RCC_APB2ENR_USART1EN; break;
    case (uint32_t)LPUART1: RCC->APB1ENR2 |= RCC_APB1ENR2_LPUART1EN; break;
    default: break;
  }
}

uint32_t RCC_WakeupUART(USART_TypeDef *uart)
{
  uint32_t sel, line; // `CCIPR` field and EXTI line of the port, RM0434 table 63
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  sel = RCC_CCIPR_USART1SEL_Pos;  line = EXTI_IMR1_IM24; break;
    case (uint32_t)LPUART1: sel = RCC_CCIPR_LPUART1SEL_Pos; line = EXTI_IMR1_IM25; break;
    default: return 0;
  }
  RCC->CCIPR = (RCC->CCIPR & ~(3u << sel)) | (2u << sel); // `10` = HSI16
  RCC->CR |= RCC_CR_HSIKERON;
  EXTI->IMR1 |= line;
  return 16000000;
}

void RCC_DisableUART(USART_TypeDef *uart)
{
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  RCC->APB2ENR  &= ~RCC_APB2ENR_USART1EN; break;
    case (uint32_t)LPUART1: RCC->APB1ENR2 &= ~RCC_APB1ENR2_LPUART1EN; break;
    default: break;
  }
}

void RCC_EnableI2C(I2C_TypeDef *i2c)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1: RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN; break;
    case (uint32_t)I2C3: RCC->APB1ENR1 |= RCC_APB1ENR1_I2C3EN; break;
    default: break;
  }
}

void RCC_DisableI2C(I2C_TypeDef *i2c)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1: RCC->APB1ENR1 &= ~RCC_APB1ENR1_I2C1EN; break;
    case (uint32_t)I2C3: RCC->APB1ENR1 &= ~RCC_APB1ENR1_I2C3EN; break;
    default: break;
  }
}

void RCC_EnableSPI(SPI_TypeDef *spi)
{
  switch((uint32_t)spi) {
    case (uint32_t)SPI1: RCC->APB2ENR  |= RCC_APB2ENR_SPI1EN; break;
    case (uint32_t)SPI2: RCC->APB1ENR1 |= RCC_APB1ENR1_SPI2EN; break;
    default: break;
  }
}

void RCC_EnableDMA(DMA_TypeDef *dma)
{
  switch((uint32_t)dma) {
    case (uint32_t)DMA1: RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN; break;
    case (uint32_t)DMA2: RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN; break;
    default: break;
  }
  RCC->AHB1ENR |= RCC_AHB1ENR_DMAMUX1EN;
}

void RCC_EnableCRC(void) { RCC->AHB1ENR |= RCC_AHB1ENR_CRCEN; }
void RCC_EnableRNG(void) { RCC->AHB3ENR |= RCC_AHB3ENR_RNGEN; }

void RCC_EnableUSB(void)
{
  // The CPU2 stack stops HSI48 once its RNG runs dry;
  // holding the `HSEM_CLK48` semaphore for the whole USB lifetime keeps the clock in CPU1 hands.
  HSEM_Wait(HSEM_CLK48);
  // `CRS_CFGR` reset selects USB SOF with the 48MHz reload
  RCC->CRRCR |= RCC_CRRCR_HSI48ON;
  while(!(RCC->CRRCR & RCC_CRRCR_HSI48RDY));
  RCC->CCIPR &= ~RCC_CCIPR_CLK48SEL; // `00` = `HSI48`
  RCC->APB1ENR1 |= RCC_APB1ENR1_CRSEN | RCC_APB1ENR1_USBEN;
  CRS->CR |= CRS_CR_AUTOTRIMEN | CRS_CR_CEN;
  PWR->CR2 |= PWR_CR2_USV; // `VDDUSB` valid, isolation off
}

//------------------------------------------------------------------------------- RCC: System Clock

uint32_t RCC_GetClock(void) { return SystemCoreClock; }

// Wait states are raised before the clock and lowered after it
static void set_flash_latency(uint32_t freq_Hz)
{
  uint32_t latency;
  if(freq_Hz > 48000000) latency = FLASH_ACR_LATENCY_3WS;
  else if(freq_Hz > 32000000) latency = FLASH_ACR_LATENCY_2WS;
  else if(freq_Hz > 16000000) latency = FLASH_ACR_LATENCY_1WS;
  else latency = FLASH_ACR_LATENCY_0WS;
  FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | latency;
  // Field must read back before the clock rises
  while((FLASH->ACR & FLASH_ACR_LATENCY) != latency);
}

// Range 2 only up to 6MHz, where it runs without wait states; the radio needs range 1
static void set_voltage_scale(uint32_t freq_Hz)
{
  uint32_t vos = (freq_Hz > 6000000) ? PWR_CR1_VOS_0 : PWR_CR1_VOS_1;
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_VOS) | vos;
  while(PWR->SR2 & PWR_SR2_VOSF);
}

// CPU2 and its radio take 32MHz at most: past it the system clock reaches them halved
static void set_cpu2_prescaler(uint32_t freq_Hz)
{
  uint32_t div = (freq_Hz > 32000000) ? RCC_EXTCFGR_C2HPRE_3 : 0; // `/2` or `/1`
  RCC->EXTCFGR = (RCC->EXTCFGR & ~RCC_EXTCFGR_C2HPRE) | div;
  while(!(RCC->EXTCFGR & RCC_EXTCFGR_C2HPREF));
}

static uint32_t set_hsi16(void)
{
  // Range 1 ahead of the clock: range 2, left by `RCC_2MHz`, needs two wait states at 16MHz
  set_voltage_scale(16000000);
  RCC->CR |= RCC_CR_HSION;
  while(!(RCC->CR & RCC_CR_HSIRDY));
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (RCC_SW_HSI << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != RCC_SW_HSI);
  RCC->CR &= ~(RCC_CR_HSEON | RCC_CR_PLLON);
  SystemCoreClock = 16000000;
  return SystemCoreClock;
}

static uint32_t set_msi(uint32_t range, uint32_t freq_Hz)
{
  RCC->CR |= RCC_CR_MSION;
  RCC->CR = (RCC->CR & ~RCC_CR_MSIRANGE) | range;
  while(!(RCC->CR & RCC_CR_MSIRDY));
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (RCC_SW_MSI << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != RCC_SW_MSI);
  RCC->CR &= ~(RCC_CR_PLLON | RCC_CR_HSEON);
  SystemCoreClock = freq_Hz;
  return freq_Hz;
}

uint32_t RCC_SetHSE(uint32_t xtal_Hz)
{
  // HSE32, the crystal of the radio, is the only one this family takes
  if(xtal_Hz != 32000000) return 0;
  // Range 1 before `HSEON`: the HSE32 that also clocks the radio starts in the range it finds
  bool rise = xtal_Hz > SystemCoreClock;
  if(rise) {
    set_voltage_scale(xtal_Hz);
    set_flash_latency(xtal_Hz);
  }
  RCC->CR |= RCC_CR_HSEON;
  uint32_t loops = RCC_HSE_START_LOOPS;
  while(!(RCC->CR & RCC_CR_HSERDY)) {
    if(--loops) continue;
    RCC->CR &= ~RCC_CR_HSEON;
    return 0;
  }
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (RCC_SW_HSE << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != RCC_SW_HSE);
  RCC->CR &= ~RCC_CR_PLLON;
  if(!rise) {
    set_flash_latency(xtal_Hz);
    set_voltage_scale(xtal_Hz);
  }
  SystemCoreClock = xtal_Hz;
  set_cpu2_prescaler(SystemCoreClock);
  return SystemCoreClock;
}

uint32_t RCC_SetPLL(uint32_t hse_Hz, uint8_t m, uint8_t n, uint8_t r)
{
  // Limits of the reference manual and the datasheet: input 2.66MHz to 16MHz,
  // VCO 96MHz to 344MHz, output 64MHz.
  if(m < 1 || m > 8 || n < 6 || n > 127 || r < 2 || r > 8) return 0;
  uint32_t input_Hz = (hse_Hz ? hse_Hz : 16000000) / m;
  if(input_Hz < 2660000 || input_Hz > 16000000) return 0;
  uint32_t vco_Hz = input_Hz * n;
  if(vco_Hz < 96000000 || vco_Hz > 344000000) return 0;
  uint32_t freq_Hz = vco_Hz / r;
  if(freq_Hz > 64000000) return 0;
  if(hse_Hz) {
    if(!RCC_SetHSE(hse_Hz)) return 0;
  }
  else set_hsi16();
  set_voltage_scale(freq_Hz);
  set_flash_latency(freq_Hz);
  RCC->CR &= ~RCC_CR_PLLON;
  while(RCC->CR & RCC_CR_PLLRDY);
  RCC->PLLCFGR = ((m - 1) << RCC_PLLCFGR_PLLM_Pos)
    | (n << RCC_PLLCFGR_PLLN_Pos)
    | ((r - 1) << RCC_PLLCFGR_PLLR_Pos)
    | RCC_PLLCFGR_PLLREN
    | ((hse_Hz ? RCC_PLLSRC_HSE : RCC_PLLSRC_HSI) << RCC_PLLCFGR_PLLSRC_Pos);
  RCC->CR |= RCC_CR_PLLON;
  while(!(RCC->CR & RCC_CR_PLLRDY));
  set_cpu2_prescaler(freq_Hz); // the source above runs at 32MHz at most, the halving goes first
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (RCC_SW_PLL << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != RCC_SW_PLL);
  SystemCoreClock = freq_Hz;
  return freq_Hz;
}

uint32_t RCC_2MHz(void)
{
  uint32_t freq_Hz = set_msi(RCC_CR_MSIRANGE_5, 2000000);
  set_cpu2_prescaler(freq_Hz);
  set_flash_latency(2000000);
  // Voltage scale last, a lower range caps the frequency
  set_voltage_scale(2000000);
  return freq_Hz;
}

uint32_t RCC_16MHz(void)
{
  uint32_t freq_Hz = set_hsi16();
  set_cpu2_prescaler(freq_Hz);
  set_flash_latency(16000000);
  return freq_Hz;
}

uint32_t RCC_48MHz(void) { return RCC_SetPLL(0, 2, 12, 2); }
uint32_t RCC_64MHz(void) { return RCC_SetPLL(0, 2, 16, 2); }

uint32_t RCC_BootClock(void)
{
  // MSI alone, raised in place: no other oscillator of the clock tree is touched
  set_voltage_scale(48000000);
  set_flash_latency(48000000);
  set_cpu2_prescaler(48000000);
  return set_msi(RCC_CR_MSIRANGE_11, 48000000);
}

uint32_t RCC_ResetClock(void)
{
  // Range 1 as after reset, raised ahead of the clock; MSI 4MHz alone would allow range 2
  set_voltage_scale(16000000);
  uint32_t freq_Hz = set_msi(RCC_CR_MSIRANGE_6, 4000000);
  RCC->CR &= ~RCC_CR_HSION;
  set_cpu2_prescaler(freq_Hz);
  set_flash_latency(freq_Hz);
  return freq_Hz;
}

static void oscillator_on(uint32_t on, uint32_t ready)
{
  RCC->CR |= on;
  while(!(RCC->CR & ready));
}

static void clock_switch(uint32_t sw)
{
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (sw << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != sw);
}

//--------------------------------------------------------------------------------------------- PWR

// `PWR` needs no clock enable on this family

void PWR_Reset(void) { NVIC_SystemReset(); }

void PWR_Sleep(PWR_SleepMode_t mode)
{
  // `LPMS`: Stop0 `000`, Stop1 `001`, Stop2 `010`, Standby `011`, Shutdown `100`
  static const uint8_t mode_bits[] = { 0b000, 0b001, 0b010, 0b011, 0b011, 0b100 };
  // `PWR_SleepMode_Error` names a wakeup cause, not a mode, and sits past the table
  if(mode >= PWR_SleepMode_Error) return;
  if((PWR->SR2 & PWR_SR2_REGLPF) && (mode == PWR_SleepMode_Stop0)) return;
  ADC_Suspend();
  // The Stop 1 setup serves every mode, `LPMS` then takes the one asked for
  uint32_t sw = PWR_StopEnter();
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS) | mode_bits[mode];
  if(mode == PWR_SleepMode_StandbySRAM) PWR->CR3 |= PWR_CR3_RRS;
  else PWR->CR3 &= ~PWR_CR3_RRS;
  SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
  __SEV(); __WFE(); __WFE();
  // `SLEEPDEEP` must not outlive the call: a later `__WFI` would enter Stop
  SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
  PWR_StopExit(sw);
  ADC_Resume();
}

// The clock tree is shared with CPU2: `HSEM_RCC` guards a change of it, and `HSEM_STOP` decides
// which CPU moves the system clock to HSI16 before Stop, the sequence of ST examples.
// `HSEM_RCC` takes a plain spin, since `PWR_Idle` runs with interrupts masked
// and the other core holds a semaphore only for a few register writes.
// HSE and PLL leave for HSI16, MSI stays: its range 2 would want more wait states at 16MHz.
uint32_t PWR_StopEnter(void)
{
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS) | PWR_CR1_LPMS_0; // mode Stop 1
  PWR->SCR = 0x001Fu; // clear `CWUF1..5`
  uint32_t sw = (RCC->CFGR & RCC_CFGR_SW) >> RCC_CFGR_SW_Pos;
  while(!HSEM_Take(HSEM_RCC));
  bool held = HSEM_Take(HSEM_STOP);
  bool cpu2_asleep = PWR->EXTSCR & (PWR_EXTSCR_C2DS | PWR_EXTSCR_C2SBF);
  if(held && cpu2_asleep) HSEM_Give(HSEM_STOP);
  if((!held || cpu2_asleep) && (sw == RCC_SW_HSE || sw == RCC_SW_PLL)) {
    oscillator_on(RCC_CR_HSION, RCC_CR_HSIRDY);
    clock_switch(RCC_SW_HSI);
  }
  HSEM_Give(HSEM_RCC);
  return sw;
}

// Stop wakes on MSI or HSI16 with the PLL and HSE off. PLL, HSE, MSI range, regulator
// and wait states keep their settings, so the oscillators the source takes only start again.
void PWR_StopExit(uint32_t sw)
{
  HSEM_Give(HSEM_STOP);
  while(!HSEM_Take(HSEM_RCC));
  bool pll = sw == RCC_SW_PLL;
  uint32_t src = pll
    ? (RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC) >> RCC_PLLCFGR_PLLSRC_Pos
    : RCC_PLLSRC_NONE;
  if(sw == RCC_SW_MSI || src == RCC_PLLSRC_MSI) oscillator_on(RCC_CR_MSION, RCC_CR_MSIRDY);
  if(sw == RCC_SW_HSI || src == RCC_PLLSRC_HSI) oscillator_on(RCC_CR_HSION, RCC_CR_HSIRDY);
  if(sw == RCC_SW_HSE || src == RCC_PLLSRC_HSE) oscillator_on(RCC_CR_HSEON, RCC_CR_HSERDY);
  if(pll) oscillator_on(RCC_CR_PLLON, RCC_CR_PLLRDY);
  clock_switch(sw);
  HSEM_Give(HSEM_RCC);
}

void PWR_SetWakeup(PWR_WakeupPin_t pin, PWR_Edge_t edge)
{
  PWR->CR3 |= PWR_CR3_EIWUL | (1u << pin);
  if(edge == PWR_Edge_Falling) PWR->CR4 |= (1u << pin);
  else PWR->CR4 &= ~(1u << pin);
}

status_t PWR_Shutdown(uint8_t wakeup_mask, uint8_t falling_mask)
{
  // AN5289 gives ownership of `C2CR1` to CPU2 once `C2BOOT` is set.
  // HCI reset only stops radio activity;
  // it does not stop CPU2, whose Stop mode would keep LSI/IWDG alive.
  // The caller must reset first and arrive here while CPU2 is still held.
  if(PWR->CR4 & PWR_CR4_C2BOOT) return ERR;
  // `nRST_SHDW` at `0` deliberately converts Shutdown entry into a low-power security reset.
  // Refuse it here so the boot hand-off cannot become a reset loop.
  if(!(FLASH->OPTR & FLASH_OPTR_nRST_SHDW)) return ERR;
  __disable_irq();
  SysTick->CTRL = 0;
  for(uint8_t i = 0; i < 2; i++) {
    NVIC->ICER[i] = 0xFFFFFFFFu;
    NVIC->ICPR[i] = 0xFFFFFFFFu;
  }
  // The thread switch and the tick are system handlers, out of reach of the controller:
  // either one left pending turns `WFI` into a plain instruction.
  SCB->ICSR = SCB_ICSR_PENDSVCLR_Msk | SCB_ICSR_PENDSTCLR_Msk;
  // Configure CPU2's reset-state selection before it is ever booted.
  // Otherwise its Stop0 reset value caps the system at Stop0 even though CPU1 asks for Shutdown.
  PWR->C2CR1 = (PWR->C2CR1 & ~PWR_C2CR1_LPMS) | PWR_C2CR1_LPMS_2;
  // Disable first and clear on both sides of the polarity/enable update.
  // This avoids carrying a wake flag raised while the pin configuration was changing.
  PWR->CR3 &= ~PWR_CR3_EWUP;
  PWR->SCR = PWR_SCR_CWUF;
  PWR->CR4 = (PWR->CR4 & ~0x1Fu) | (falling_mask & 0x1Fu);
  PWR->CR3 = (PWR->CR3 & ~PWR_CR3_EWUP) | (wakeup_mask & 0x1Fu);
  PWR->SCR = PWR_SCR_CWUF;
  // A probe may have left low-power debug enabled.
  // On STM32WB that keeps enough of the domain alive for IWDG to run,
  // producing the misleading "Shutdown then reset".
  DBGMCU->CR &= ~(DBGMCU_CR_DBG_SLEEP | DBGMCU_CR_DBG_STOP | DBGMCU_CR_DBG_STANDBY);
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS) | PWR_CR1_LPMS_2;
  SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
  // `WFI` is allowed to act as a `NOP` on a simultaneous debug/wakeup request.
  // Shutdown is terminal, so never fall through into half-torn-down application code.
  while(1) {
    __DSB();
    __WFI();
  }
}

//-------------------------------------------------------------------------------------------- BKPR

void BKPR_Write(BKPR_t reg, uint32_t value)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_RTCAPBEN;
  RCC->BDCR |= RCC_BDCR_RTCEN;
  PWR->CR1 |= PWR_CR1_DBP;
  while(!(PWR->CR1 & PWR_CR1_DBP));
  // The backup registers live in `RTC` on this family
  (&RTC->BKP0R)[reg] = value;
  PWR->CR1 &= ~PWR_CR1_DBP;
}

uint32_t BKPR_Read(BKPR_t reg)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_RTCAPBEN;
  return (&RTC->BKP0R)[reg];
}

void BKP_DomainReset(void)
{
  if(!BOR_WasReset()) return; // only a power-on can corrupt the domain
  PWR->CR1 |= PWR_CR1_DBP;
  while(!(PWR->CR1 & PWR_CR1_DBP));
  RCC->BDCR = RCC_BDCR_BDRST; // `BDRST` on, `LSCO`, `LSE` and `RTCSEL` cleared
  unused(RCC->BDCR); // the read back lengthens the reset pulse
  RCC->BDCR = 0;
}

//-------------------------------------------------------------------------------------------- IWDG

void IWDG_Init(IWDG_Time_t prescaler, uint16_t reload)
{
  if(reload > 0x0FFFu) reload = 0x0FFFu;
  // A halted core would starve the dog: pause it whenever the debugger holds the CPU
  DBGMCU->APB1FZR1 |= DBGMCU_APB1FZR1_DBG_IWDG_STOP;
  RCC->CSR |= RCC_CSR_LSI1ON;
  while(!(RCC->CSR & RCC_CSR_LSI1RDY));
  IWDG->KR = IWDG_KEY_START;
  IWDG->KR = IWDG_KEY_ACCESS;
  IWDG->PR = prescaler;
  IWDG->RLR = reload;
  while(IWDG->SR);
  IWDG->KR = IWDG_KEY_REFRESH;
}

void IWDG_Refresh(void) { IWDG->KR = IWDG_KEY_REFRESH; }

// The smallest tick that covers the timeout, so the resolution stays the finest possible
void IWDG_Init_ms(uint32_t timeout_ms)
{
  uint8_t time = IWDG_Time_125us;
  uint32_t reload;
  while((reload = (timeout_ms * 8) >> time) > 0x0FFFu && time < IWDG_Time_8ms) time++;
  if(!reload) reload = 1;
  IWDG_Init((IWDG_Time_t)time, (uint16_t)reload);
}

// `RMVF` clears every reset flag at once:
// latched on the first read, so `IWDG_WasReset` and `BOR_WasReset` do not clobber each other.
static uint32_t rst_csr;
static bool rst_latched;

static uint32_t rst_flags(void)
{
  if(!rst_latched) {
    rst_csr = RCC->CSR;
    RCC->CSR |= RCC_CSR_RMVF;
    rst_latched = true;
  }
  return rst_csr;
}

bool IWDG_WasReset(void) { return (rst_flags() & RCC_CSR_IWDGRSTF) != 0; }

//--------------------------------------------------------------------------------------------- BOR

BOR_Level_t BOR_GetLevel(void)
{
  // `BOR_LEV` maps 1:1 to `BOR_Level_t`
  return (BOR_Level_t)((FLASH->OPTR & FLASH_OPTR_BOR_LEV) >> FLASH_OPTR_BOR_LEV_Pos);
}

status_t BOR_SetLevel(BOR_Level_t level)
{
  if(level > BOR_Level_2V8) level = BOR_Level_2V8;
  if(BOR_GetLevel() == level) return OK; // no flash wear, no reset
  uint32_t optr = FLASH->OPTR & ~FLASH_OPTR_BOR_LEV;
  optr |= (uint32_t)level << FLASH_OPTR_BOR_LEV_Pos;
  return FLASH_OptionWrite(&FLASH->OPTR, optr);
}

bool BOR_WasReset(void) { return (rst_flags() & RCC_CSR_BORRSTF) != 0; }

//-------------------------------------------------------------------------------------------------
