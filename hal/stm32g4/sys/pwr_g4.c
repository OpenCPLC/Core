// hal/stm32g4/sys/pwr_g4.c

#include "pwr.h"

#include "adc.h"
#include "flash.h"

//--------------------------------------------------------------------------------------- Constants

#define IWDG_KEY_REFRESH 0xAAAAu
#define IWDG_KEY_ACCESS  0x5555u
#define IWDG_KEY_START   0xCCCCu

// System clock source, the `SW` and `SWS` fields
#define RCC_SW_HSI 1u
#define RCC_SW_HSE 2u
#define RCC_SW_PLL 3u

// PLL source, the `PLLSRC` field
#define RCC_PLLSRC_HSI 2u
#define RCC_PLLSRC_HSE 3u

// Rounds of the `HSERDY` poll, about 0.2s at HSI16: a crystal starts in a few milliseconds
#define RCC_HSE_START_LOOPS 0x80000u

//------------------------------------------------------------------------------- RCC: Clock Enable

void RCC_EnableTIM(TIM_TypeDef *tim)
{
  switch((uint32_t)tim) {
    case (uint32_t)TIM1:   RCC->APB2ENR  |= RCC_APB2ENR_TIM1EN; break;
    case (uint32_t)TIM2:   RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN; break;
    case (uint32_t)TIM3:   RCC->APB1ENR1 |= RCC_APB1ENR1_TIM3EN; break;
    case (uint32_t)TIM4:   RCC->APB1ENR1 |= RCC_APB1ENR1_TIM4EN; break;
    case (uint32_t)TIM5:   RCC->APB1ENR1 |= RCC_APB1ENR1_TIM5EN; break;
    case (uint32_t)TIM6:   RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN; break;
    case (uint32_t)TIM7:   RCC->APB1ENR1 |= RCC_APB1ENR1_TIM7EN; break;
    case (uint32_t)TIM8:   RCC->APB2ENR  |= RCC_APB2ENR_TIM8EN; break;
    case (uint32_t)TIM15:  RCC->APB2ENR  |= RCC_APB2ENR_TIM15EN; break;
    case (uint32_t)TIM16:  RCC->APB2ENR  |= RCC_APB2ENR_TIM16EN; break;
    case (uint32_t)TIM17:  RCC->APB2ENR  |= RCC_APB2ENR_TIM17EN; break;
    case (uint32_t)TIM20:  RCC->APB2ENR  |= RCC_APB2ENR_TIM20EN; break;
    case (uint32_t)LPTIM1: RCC->APB1ENR1 |= RCC_APB1ENR1_LPTIM1EN; break;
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
    case (uint32_t)GPIOF: RCC->AHB2ENR |= RCC_AHB2ENR_GPIOFEN; break;
    case (uint32_t)GPIOG: RCC->AHB2ENR |= RCC_AHB2ENR_GPIOGEN; break;
    default: break;
  }
}

void RCC_EnableUART(USART_TypeDef *uart)
{
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  RCC->APB2ENR  |= RCC_APB2ENR_USART1EN; break;
    case (uint32_t)USART2:  RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN; break;
    case (uint32_t)USART3:  RCC->APB1ENR1 |= RCC_APB1ENR1_USART3EN; break;
    case (uint32_t)UART4:   RCC->APB1ENR1 |= RCC_APB1ENR1_UART4EN; break;
    case (uint32_t)UART5:   RCC->APB1ENR1 |= RCC_APB1ENR1_UART5EN; break;
    case (uint32_t)LPUART1: RCC->APB1ENR2 |= RCC_APB1ENR2_LPUART1EN; break;
    default: break;
  }
}

uint32_t RCC_WakeupUART(USART_TypeDef *uart)
{
  uint32_t sel, line; // `CCIPR` field and EXTI line of the port, RM0440 table 101
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  sel = RCC_CCIPR_USART1SEL_Pos;  line = 25; break;
    case (uint32_t)USART2:  sel = RCC_CCIPR_USART2SEL_Pos;  line = 26; break;
    case (uint32_t)USART3:  sel = RCC_CCIPR_USART3SEL_Pos;  line = 28; break;
    case (uint32_t)UART4:   sel = RCC_CCIPR_UART4SEL_Pos;   line = 34; break;
    case (uint32_t)UART5:   sel = RCC_CCIPR_UART5SEL_Pos;   line = 35; break;
    case (uint32_t)LPUART1: sel = RCC_CCIPR_LPUART1SEL_Pos; line = 36; break;
    default: return 0;
  }
  RCC->CCIPR = (RCC->CCIPR & ~(3u << sel)) | (2u << sel); // `10` = HSI16
  RCC->CR |= RCC_CR_HSIKERON;
  if(line < 32) EXTI->IMR1 |= 1u << line;
  else EXTI->IMR2 |= 1u << (line - 32);
  return 16000000;
}

void RCC_DisableUART(USART_TypeDef *uart)
{
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  RCC->APB2ENR  &= ~RCC_APB2ENR_USART1EN; break;
    case (uint32_t)USART2:  RCC->APB1ENR1 &= ~RCC_APB1ENR1_USART2EN; break;
    case (uint32_t)USART3:  RCC->APB1ENR1 &= ~RCC_APB1ENR1_USART3EN; break;
    case (uint32_t)UART4:   RCC->APB1ENR1 &= ~RCC_APB1ENR1_UART4EN; break;
    case (uint32_t)UART5:   RCC->APB1ENR1 &= ~RCC_APB1ENR1_UART5EN; break;
    case (uint32_t)LPUART1: RCC->APB1ENR2 &= ~RCC_APB1ENR2_LPUART1EN; break;
    default: break;
  }
}

// Kernel clock HSI16 whatever the system clock, the clock `I2C_TIMING_...` presets take here
void RCC_EnableI2C(I2C_TypeDef *i2c)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1:
      RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_I2C1SEL) | RCC_CCIPR_I2C1SEL_1;
      RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN;
      break;
    case (uint32_t)I2C2:
      RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_I2C2SEL) | RCC_CCIPR_I2C2SEL_1;
      RCC->APB1ENR1 |= RCC_APB1ENR1_I2C2EN;
      break;
    case (uint32_t)I2C3:
      RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_I2C3SEL) | RCC_CCIPR_I2C3SEL_1;
      RCC->APB1ENR1 |= RCC_APB1ENR1_I2C3EN;
      break;
    case (uint32_t)I2C4:
      RCC->CCIPR2 = (RCC->CCIPR2 & ~RCC_CCIPR2_I2C4SEL) | RCC_CCIPR2_I2C4SEL_1;
      RCC->APB1ENR2 |= RCC_APB1ENR2_I2C4EN;
      break;
    default: break;
  }
}

void RCC_DisableI2C(I2C_TypeDef *i2c)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1: RCC->APB1ENR1 &= ~RCC_APB1ENR1_I2C1EN; break;
    case (uint32_t)I2C2: RCC->APB1ENR1 &= ~RCC_APB1ENR1_I2C2EN; break;
    case (uint32_t)I2C3: RCC->APB1ENR1 &= ~RCC_APB1ENR1_I2C3EN; break;
    case (uint32_t)I2C4: RCC->APB1ENR2 &= ~RCC_APB1ENR2_I2C4EN; break;
    default: break;
  }
}

void RCC_EnableSPI(SPI_TypeDef *spi)
{
  switch((uint32_t)spi) {
    case (uint32_t)SPI1: RCC->APB2ENR  |= RCC_APB2ENR_SPI1EN; break;
    case (uint32_t)SPI2: RCC->APB1ENR1 |= RCC_APB1ENR1_SPI2EN; break;
    case (uint32_t)SPI3: RCC->APB1ENR1 |= RCC_APB1ENR1_SPI3EN; break;
    case (uint32_t)SPI4: RCC->APB2ENR  |= RCC_APB2ENR_SPI4EN; break;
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
void RCC_EnableRNG(void) { RCC->AHB2ENR |= RCC_AHB2ENR_RNGEN; }

void RCC_EnableUSB(void)
{
  // `CRS_CFGR` reset selects USB SOF with the 48MHz reload
  RCC->CRRCR |= RCC_CRRCR_HSI48ON;
  while(!(RCC->CRRCR & RCC_CRRCR_HSI48RDY));
  RCC->CCIPR &= ~RCC_CCIPR_CLK48SEL; // `00` = `HSI48`
  RCC->APB1ENR1 |= RCC_APB1ENR1_CRSEN | RCC_APB1ENR1_USBEN;
  CRS->CR |= CRS_CR_AUTOTRIMEN | CRS_CR_CEN;
}

//------------------------------------------------------------------------------- RCC: System Clock

uint32_t RCC_GetClock(void) { return SystemCoreClock; }

// Range 2 up to 12MHz, where it runs without wait states, range 1 above it,
// boost past 150MHz; a raise goes before the clock and a cut after it.
static void set_voltage_scale(uint32_t freq_Hz)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
  if(freq_Hz <= 12000000) {
    PWR->CR1 = (PWR->CR1 & ~PWR_CR1_VOS) | PWR_CR1_VOS_1;
    return;
  }
  // `R1MODE` cleared is boost
  if(freq_Hz > 150000000) PWR->CR5 &= ~PWR_CR5_R1MODE;
  else PWR->CR5 |= PWR_CR5_R1MODE;
  if((PWR->CR1 & PWR_CR1_VOS) == PWR_CR1_VOS_0) return;
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_VOS) | PWR_CR1_VOS_0;
  while(PWR->SR2 & PWR_SR2_VOSF);
}

// One wait state per 12MHz of HCLK in range 2, per 30MHz in range 1 and per 34MHz in boost,
// taken for the range `set_voltage_scale` picks for the same frequency.
static void set_flash_latency(uint32_t freq_Hz)
{
  uint32_t step_Hz = 34000000;
  if(freq_Hz <= 12000000) step_Hz = 12000000;
  else if(freq_Hz <= 150000000) step_Hz = 30000000;
  uint32_t latency = (freq_Hz - 1) / step_Hz;
  FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | latency;
  // Field must read back before the clock rises
  while((FLASH->ACR & FLASH_ACR_LATENCY) != latency);
}

static void set_hclk_divider(uint32_t hpre) { RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_HPRE) | hpre; }

// HSI16 at full HCLK, the source every other setting starts from
static void set_hsi16(void)
{
  // Range 1 ahead of the clock: range 2, left by `RCC_2MHz`, caps the HCLK raised here
  if((PWR->CR1 & PWR_CR1_VOS) != PWR_CR1_VOS_0) set_voltage_scale(16000000);
  RCC->CR |= RCC_CR_HSION;
  while(!(RCC->CR & RCC_CR_HSIRDY));
  // Off a clock past 80MHz through HCLK halved, as on the way up
  if(SystemCoreClock > 80000000) set_hclk_divider(RCC_CFGR_HPRE_DIV2);
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (RCC_SW_HSI << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != RCC_SW_HSI);
  set_hclk_divider(RCC_CFGR_HPRE_DIV1);
  RCC->CR &= ~(RCC_CR_HSEON | RCC_CR_PLLON);
  SystemCoreClock = 16000000;
}

uint32_t RCC_SetHSE(uint32_t xtal_Hz)
{
  if(xtal_Hz < 4000000 || xtal_Hz > 48000000) return 0;
  RCC->CR |= RCC_CR_HSEON;
  uint32_t loops = RCC_HSE_START_LOOPS;
  while(!(RCC->CR & RCC_CR_HSERDY)) {
    if(--loops) continue;
    RCC->CR &= ~RCC_CR_HSEON;
    return 0;
  }
  bool rise = xtal_Hz > SystemCoreClock;
  if(rise) {
    set_voltage_scale(xtal_Hz);
    set_flash_latency(xtal_Hz);
  }
  // Off a clock past 80MHz through HCLK halved, as on the way up
  if(SystemCoreClock > 80000000) set_hclk_divider(RCC_CFGR_HPRE_DIV2);
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (RCC_SW_HSE << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != RCC_SW_HSE);
  set_hclk_divider(RCC_CFGR_HPRE_DIV1);
  RCC->CR &= ~RCC_CR_PLLON;
  if(!rise) {
    set_flash_latency(xtal_Hz);
    set_voltage_scale(xtal_Hz);
  }
  SystemCoreClock = xtal_Hz;
  return xtal_Hz;
}

uint32_t RCC_SetPLL(uint32_t hse_Hz, uint8_t m, uint8_t n, uint8_t r)
{
  // Limits of the reference manual and the datasheet: input 2.66MHz to 16MHz,
  // VCO 96MHz to 344MHz, output 170MHz.
  if(m < 1 || m > 16 || n < 8 || n > 127 || r < 2 || r > 8 || (r & 1)) return 0;
  uint32_t input_Hz = (hse_Hz ? hse_Hz : 16000000) / m;
  if(input_Hz < 2660000 || input_Hz > 16000000) return 0;
  uint32_t vco_Hz = input_Hz * n;
  if(vco_Hz < 96000000 || vco_Hz > 344000000) return 0;
  uint32_t freq_Hz = vco_Hz / r;
  if(freq_Hz > 170000000) return 0;
  if(hse_Hz) {
    if(!RCC_SetHSE(hse_Hz)) return 0;
  }
  else set_hsi16();
  bool rise = freq_Hz > SystemCoreClock;
  if(rise) {
    set_voltage_scale(freq_Hz);
    set_flash_latency(freq_Hz);
  }
  RCC->CR &= ~RCC_CR_PLLON;
  while(RCC->CR & RCC_CR_PLLRDY);
  RCC->PLLCFGR = ((uint32_t)(m - 1) << RCC_PLLCFGR_PLLM_Pos)
    | ((uint32_t)n << RCC_PLLCFGR_PLLN_Pos)
    | ((uint32_t)(r / 2 - 1) << RCC_PLLCFGR_PLLR_Pos)
    | RCC_PLLCFGR_PLLREN
    | ((hse_Hz ? RCC_PLLSRC_HSE : RCC_PLLSRC_HSI) << RCC_PLLCFGR_PLLSRC_Pos);
  RCC->CR |= RCC_CR_PLLON;
  while(!(RCC->CR & RCC_CR_PLLRDY));
  // Past 80MHz the switch goes through HCLK halved for at least 1µs, against a current step
  bool halve = freq_Hz > 80000000;
  if(halve) set_hclk_divider(RCC_CFGR_HPRE_DIV2);
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (RCC_SW_PLL << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != RCC_SW_PLL);
  if(halve) {
    for(volatile uint32_t i = 0; i < 64; i++); // over 1µs at 85MHz
    set_hclk_divider(RCC_CFGR_HPRE_DIV1);
  }
  if(!rise) {
    set_flash_latency(freq_Hz);
    set_voltage_scale(freq_Hz);
  }
  SystemCoreClock = freq_Hz;
  return freq_Hz;
}

uint32_t RCC_2MHz(void)
{
  // No divider in front of the system clock on this family, so HCLK takes HSI16 over 8
  set_hsi16();
  set_hclk_divider(RCC_CFGR_HPRE_DIV8);
  set_flash_latency(2000000);
  // Voltage scale last, a lower range caps the frequency
  set_voltage_scale(2000000);
  SystemCoreClock = 2000000;
  return SystemCoreClock;
}

uint32_t RCC_16MHz(void)
{
  set_hsi16();
  set_flash_latency(16000000);
  set_voltage_scale(16000000);
  return SystemCoreClock;
}

uint32_t RCC_48MHz(void) { return RCC_SetPLL(0, 4, 48, 4); }
uint32_t RCC_64MHz(void) { return RCC_SetPLL(0, 4, 64, 4); }
uint32_t RCC_170MHz(void) { return RCC_SetPLL(0, 4, 85, 2); }
uint32_t RCC_BootClock(void) { return RCC_170MHz(); }
uint32_t RCC_ResetClock(void) { return RCC_16MHz(); } // HSI16 in range 1, no wait state

//--------------------------------------------------------------------------------------------- PWR

void PWR_Reset(void) { NVIC_SystemReset(); }

void PWR_Sleep(PWR_SleepMode_t mode)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
  // `LPMS`: Stop0 `000`, Stop1 `001`, Standby `011`, Shutdown `100`; no Stop2, it maps to Stop1
  static const uint8_t mode_bits[] = { 0b000, 0b001, 0b001, 0b011, 0b011, 0b100 };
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

uint32_t PWR_StopEnter(void)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS) | PWR_CR1_LPMS_STOP1;
  PWR->SCR = PWR_SCR_CWUF | PWR_SCR_CSBF; // clear every wakeup flag
  // Stop leaves the system clock for HSI16 with the PLL and HSE off
  return (RCC->CFGR & RCC_CFGR_SW) >> RCC_CFGR_SW_Pos;
}

// PLL, HSE, regulator and wait states keep their settings through Stop,
// so the source only starts again.
void PWR_StopExit(uint32_t sw)
{
  bool pll = sw == RCC_SW_PLL;
  uint32_t pll_src = (RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC) >> RCC_PLLCFGR_PLLSRC_Pos;
  if(sw == RCC_SW_HSE || (pll && pll_src == RCC_PLLSRC_HSE)) {
    RCC->CR |= RCC_CR_HSEON;
    while(!(RCC->CR & RCC_CR_HSERDY));
  }
  if(pll) {
    RCC->CR |= RCC_CR_PLLON;
    while(!(RCC->CR & RCC_CR_PLLRDY));
  }
  bool halve = pll && SystemCoreClock > 80000000;
  if(halve) set_hclk_divider(RCC_CFGR_HPRE_DIV2);
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (sw << RCC_CFGR_SW_Pos);
  while(((RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos) != sw);
  if(halve) {
    for(volatile uint32_t i = 0; i < 64; i++); // over 1µs at 85MHz
    set_hclk_divider(RCC_CFGR_HPRE_DIV1);
  }
}

void PWR_SetWakeup(PWR_WakeupPin_t pin, PWR_Edge_t edge)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
  PWR->CR3 |= PWR_CR3_EIWF | (1u << pin);
  if(edge == PWR_Edge_Falling) PWR->CR4 |= (1u << pin);
  else PWR->CR4 &= ~(1u << pin);
}

status_t PWR_Shutdown(uint8_t wakeup_mask, uint8_t falling_mask)
{
  // `nRST_SHDW` at `0` turns Shutdown entry into a reset, which a boot hand-off would repeat
  if(!(FLASH->OPTR & FLASH_OPTR_nRST_SHDW)) return ERR;
  RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
  __disable_irq();
  SysTick->CTRL = 0;
  // 102 interrupt lines, four words of the controller
  for(uint8_t i = 0; i < 4; i++) {
    NVIC->ICER[i] = 0xFFFFFFFFu;
    NVIC->ICPR[i] = 0xFFFFFFFFu;
  }
  // The thread switch and the tick are system handlers, out of reach of the controller:
  // either one left pending turns `WFI` into a plain instruction.
  SCB->ICSR = SCB_ICSR_PENDSVCLR_Msk | SCB_ICSR_PENDSTCLR_Msk;
  // Pins off and flags cleared on both sides of the polarity update,
  // so no flag raised while the configuration was changing wakes the core at once.
  PWR->CR3 &= ~PWR_CR3_EWUP;
  PWR->SCR = PWR_SCR_CWUF;
  PWR->CR4 = (PWR->CR4 & ~0x1Fu) | (falling_mask & 0x1Fu);
  PWR->CR3 = (PWR->CR3 & ~PWR_CR3_EWUP) | (wakeup_mask & 0x1Fu);
  PWR->SCR = PWR_SCR_CWUF;
  // Low-power debug left on by a probe keeps the domain powered
  DBGMCU->CR &= ~(DBGMCU_CR_DBG_SLEEP | DBGMCU_CR_DBG_STOP | DBGMCU_CR_DBG_STANDBY);
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS) | PWR_CR1_LPMS_SHUTDOWN;
  SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
  // `WFI` may act as a `NOP` on a simultaneous debug or wakeup request,
  // and Shutdown is terminal, so it never falls through into application code.
  while(1) {
    __DSB();
    __WFI();
  }
}

//-------------------------------------------------------------------------------------------- BKPR

void BKPR_Write(BKPR_t reg, uint32_t value)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN | RCC_APB1ENR1_RTCAPBEN;
  PWR->CR1 |= PWR_CR1_DBP;
  while(!(PWR->CR1 & PWR_CR1_DBP));
  // The backup registers live in `TAMP` on this family
  (&TAMP->BKP0R)[reg] = value;
  PWR->CR1 &= ~PWR_CR1_DBP;
}

uint32_t BKPR_Read(BKPR_t reg)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_RTCAPBEN;
  return (&TAMP->BKP0R)[reg];
}

void BKP_DomainReset(void)
{
  if(!BOR_WasReset()) return; // only a power-on can corrupt the domain
  RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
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
  RCC->CSR |= RCC_CSR_LSION;
  while(!(RCC->CSR & RCC_CSR_LSIRDY));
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
