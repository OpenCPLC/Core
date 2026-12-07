// hal/stm32g0/sys/pwr_g0.c

#include "pwr.h"

#include "adc.h"
#include "flash.h"

//--------------------------------------------------------------------------------------- Constants

#define IWDG_KEY_REFRESH 0xAAAAu
#define IWDG_KEY_ACCESS  0x5555u
#define IWDG_KEY_START   0xCCCCu

// Rounds of the `HSERDY` poll, about 0.2s at HSI16: a crystal starts in a few milliseconds
#define RCC_HSE_START_LOOPS 0x80000u

//------------------------------------------------------------------------------------------- Remap

void RAMP_PA11_PA12(void)
{
  RCC->APBENR2 |= RCC_APBENR2_SYSCFGEN;
  SYSCFG->CFGR1 |= SYSCFG_CFGR1_PA12_RMP | SYSCFG_CFGR1_PA11_RMP;
}

//------------------------------------------------------------------------------- RCC: Clock Enable

void RCC_EnableTIM(TIM_TypeDef *tim)
{
  switch((uint32_t)tim) {
    case (uint32_t)TIM1:  RCC->APBENR2 |= RCC_APBENR2_TIM1EN; break;
    case (uint32_t)TIM2:  RCC->APBENR1 |= RCC_APBENR1_TIM2EN; break;
    case (uint32_t)TIM3:  RCC->APBENR1 |= RCC_APBENR1_TIM3EN; break;
    case (uint32_t)TIM6:  RCC->APBENR1 |= RCC_APBENR1_TIM6EN; break;
    case (uint32_t)TIM7:  RCC->APBENR1 |= RCC_APBENR1_TIM7EN; break;
    case (uint32_t)TIM14: RCC->APBENR2 |= RCC_APBENR2_TIM14EN; break;
    case (uint32_t)TIM15: RCC->APBENR2 |= RCC_APBENR2_TIM15EN; break;
    case (uint32_t)TIM16: RCC->APBENR2 |= RCC_APBENR2_TIM16EN; break;
    case (uint32_t)TIM17: RCC->APBENR2 |= RCC_APBENR2_TIM17EN; break;
    default: break;
  }
}

void RCC_EnableGPIO(GPIO_TypeDef *gpio)
{
  switch((uint32_t)gpio) {
    case (uint32_t)GPIOA: RCC->IOPENR |= RCC_IOPENR_GPIOAEN; break;
    case (uint32_t)GPIOB: RCC->IOPENR |= RCC_IOPENR_GPIOBEN; break;
    case (uint32_t)GPIOC: RCC->IOPENR |= RCC_IOPENR_GPIOCEN; break;
    case (uint32_t)GPIOD: RCC->IOPENR |= RCC_IOPENR_GPIODEN; break;
    case (uint32_t)GPIOF: RCC->IOPENR |= RCC_IOPENR_GPIOFEN; break;
    default: break;
  }
}

void RCC_EnableUART(USART_TypeDef *uart)
{
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  RCC->APBENR2 |= RCC_APBENR2_USART1EN; break;
    case (uint32_t)USART2:  RCC->APBENR1 |= RCC_APBENR1_USART2EN; break;
    case (uint32_t)USART3:  RCC->APBENR1 |= RCC_APBENR1_USART3EN; break;
    case (uint32_t)USART4:  RCC->APBENR1 |= RCC_APBENR1_USART4EN; break;
    case (uint32_t)LPUART1: RCC->APBENR1 |= RCC_APBENR1_LPUART1EN; break;
    #ifdef LPUART2
      case (uint32_t)LPUART2: RCC->APBENR1 |= RCC_APBENR1_LPUART2EN; break;
    #endif
    default: break;
  }
}

// `USARTxSEL` at `10`, HSI16; the line of each port from the EXTI table of RM0444
uint32_t RCC_WakeupUART(USART_TypeDef *uart)
{
  uint32_t sel, line;
  switch((uint32_t)uart) {
    case (uint32_t)USART1:   sel = RCC_CCIPR_USART1SEL_Pos;  line = EXTI_IMR1_IM25; break;
    case (uint32_t)USART2:   sel = RCC_CCIPR_USART2SEL_Pos;  line = EXTI_IMR1_IM26; break;
    #ifdef RCC_CCIPR_USART3SEL
      case (uint32_t)USART3: sel = RCC_CCIPR_USART3SEL_Pos;  line = EXTI_IMR1_IM24; break;
    #endif
    case (uint32_t)LPUART1:  sel = RCC_CCIPR_LPUART1SEL_Pos; line = EXTI_IMR1_IM28; break;
    default: return 0;
  }
  RCC->CCIPR = (RCC->CCIPR & ~(3u << sel)) | (2u << sel);
  RCC->CR |= RCC_CR_HSIKERON;
  EXTI->IMR1 |= line;
  return 16000000;
}

void RCC_DisableUART(USART_TypeDef *uart)
{
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  RCC->APBENR2 &= ~RCC_APBENR2_USART1EN; break;
    case (uint32_t)USART2:  RCC->APBENR1 &= ~RCC_APBENR1_USART2EN; break;
    case (uint32_t)USART3:  RCC->APBENR1 &= ~RCC_APBENR1_USART3EN; break;
    case (uint32_t)USART4:  RCC->APBENR1 &= ~RCC_APBENR1_USART4EN; break;
    case (uint32_t)LPUART1: RCC->APBENR1 &= ~RCC_APBENR1_LPUART1EN; break;
    #ifdef LPUART2
      case (uint32_t)LPUART2: RCC->APBENR1 &= ~RCC_APBENR1_LPUART2EN; break;
    #endif
    default: break;
  }
}

void RCC_EnableI2C(I2C_TypeDef *i2c)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1: RCC->APBENR1 |= RCC_APBENR1_I2C1EN; break;
    case (uint32_t)I2C2: RCC->APBENR1 |= RCC_APBENR1_I2C2EN; break;
    default: break;
  }
}

void RCC_DisableI2C(I2C_TypeDef *i2c)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1: RCC->APBENR1 &= ~RCC_APBENR1_I2C1EN; break;
    case (uint32_t)I2C2: RCC->APBENR1 &= ~RCC_APBENR1_I2C2EN; break;
    default: break;
  }
}

void RCC_EnableSPI(SPI_TypeDef *spi)
{
  switch((uint32_t)spi) {
    case (uint32_t)SPI1: RCC->APBENR2 |= RCC_APBENR2_SPI1EN; break;
    case (uint32_t)SPI2: RCC->APBENR1 |= RCC_APBENR1_SPI2EN; break;
    default: break;
  }
}

void RCC_EnableDMA(DMA_TypeDef *dma)
{
  switch((uint32_t)dma) {
    case (uint32_t)DMA1: RCC->AHBENR |= RCC_AHBENR_DMA1EN; break;
    #ifdef DMA2
      case (uint32_t)DMA2: RCC->AHBENR |= RCC_AHBENR_DMA2EN; break;
    #endif
    default: break;
  }
}

void RCC_EnableCRC(void) { RCC->AHBENR |= RCC_AHBENR_CRCEN; }
void RCC_EnableRNG(void) { RCC->AHBENR |= RCC_AHBENR_RNGEN; }

#ifdef USB_DRD_FS
void RCC_EnableUSB(void)
{
  // `CRS_CFGR` reset selects USB SOF with 48MHz reload
  RCC->CR |= RCC_CR_HSI48ON;
  while(!(RCC->CR & RCC_CR_HSI48RDY));
  RCC->CCIPR2 &= ~RCC_CCIPR2_USBSEL; // `00` = `HSI48`
  RCC->APBENR1 |= RCC_APBENR1_CRSEN | RCC_APBENR1_USBEN | RCC_APBENR1_PWREN;
  CRS->CR |= CRS_CR_AUTOTRIMEN | CRS_CR_CEN;
  PWR->CR2 |= PWR_CR2_USV; // `VDDUSB` valid, isolation off
}
#endif

//------------------------------------------------------------------------------- RCC: System Clock

uint32_t RCC_GetClock(void) { return SystemCoreClock; }

// Wait-state count, not a bit mask: the header's `FLASH_ACR_LATENCY_0/1/2` are masks.
// Raised before the clock and lowered after it.
static void set_flash_latency(uint32_t freq_Hz)
{
  uint32_t latency;
  if(freq_Hz > 48000000) latency = 2;
  else if(freq_Hz > 24000000) latency = 1;
  else latency = 0;
  FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | latency;
  // Field must read back before the clock rises
  while((FLASH->ACR & FLASH_ACR_LATENCY) != latency);
}

// Low-power run caps the clock at 2MHz, so it ends before any switch; `RCC_2MHz` enters it again
static void lpr_exit(void)
{
  if(!(PWR->CR1 & PWR_CR1_LPR)) return;
  PWR->CR1 &= ~PWR_CR1_LPR;
  while(PWR->SR2 & PWR_SR2_REGLPF);
}

static uint32_t set_hsi(uint8_t div)
{
  lpr_exit();
  if(div > 7) div = 7;
  RCC->CR = (RCC->CR & ~RCC_CR_HSIDIV) | (div << RCC_CR_HSIDIV_Pos) | RCC_CR_HSION;
  while(!(RCC->CR & RCC_CR_HSIRDY));
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW);
  while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSISYS);
  RCC->CR &= ~(RCC_CR_HSEON | RCC_CR_PLLON);
  SystemCoreClockUpdate();
  return SystemCoreClock;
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
  lpr_exit();
  bool rise = xtal_Hz > SystemCoreClock;
  if(rise) set_flash_latency(xtal_Hz);
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_0;
  while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE);
  RCC->CR &= ~RCC_CR_PLLON;
  if(!rise) set_flash_latency(xtal_Hz);
  SystemCoreClock = xtal_Hz;
  return xtal_Hz;
}

uint32_t RCC_SetPLL(uint32_t hse_Hz, uint8_t m, uint8_t n, uint8_t r)
{
  // Limits of the reference manual and the datasheet: input 2.66MHz to 16MHz,
  // VCO 96MHz to 344MHz, output 64MHz.
  if(m < 1 || m > 8 || n < 8 || n > 86 || r < 2 || r > 8) return 0;
  uint32_t input_Hz = (hse_Hz ? hse_Hz : 16000000) / m;
  if(input_Hz < 2660000 || input_Hz > 16000000) return 0;
  uint32_t vco_Hz = input_Hz * n;
  if(vco_Hz < 96000000 || vco_Hz > 344000000) return 0;
  uint32_t freq_Hz = vco_Hz / r;
  if(freq_Hz > 64000000) return 0;
  if(hse_Hz) {
    if(!RCC_SetHSE(hse_Hz)) return 0;
  }
  else set_hsi(0);
  set_flash_latency(freq_Hz);
  RCC->CR &= ~RCC_CR_PLLON;
  while(RCC->CR & RCC_CR_PLLRDY);
  // `PLLR` holds the divider less one, `000` is reserved
  RCC->PLLCFGR = ((uint32_t)(m - 1) << RCC_PLLCFGR_PLLM_Pos)
    | ((uint32_t)n << RCC_PLLCFGR_PLLN_Pos)
    | ((uint32_t)(r - 1) << RCC_PLLCFGR_PLLR_Pos)
    | RCC_PLLCFGR_PLLREN
    | (hse_Hz ? RCC_PLLCFGR_PLLSRC_HSE : RCC_PLLCFGR_PLLSRC_HSI);
  RCC->CR |= RCC_CR_PLLON;
  while(!(RCC->CR & RCC_CR_PLLRDY));
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_1;
  while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLLRCLK);
  SystemCoreClock = freq_Hz;
  return freq_Hz;
}

uint32_t RCC_2MHz(void)
{
  RCC->APBENR1 |= RCC_APBENR1_PWREN;
  set_hsi(3);
  set_flash_latency(2000000);
  // Low-power run comes last, it caps the frequency further still
  PWR->CR1 |= PWR_CR1_LPR;
  while(!(PWR->SR2 & PWR_SR2_REGLPF));
  return SystemCoreClock;
}

uint32_t RCC_16MHz(void)
{
  uint32_t freq_Hz = set_hsi(0);
  set_flash_latency(16000000);
  return freq_Hz;
}

uint32_t RCC_48MHz(void) { return RCC_SetPLL(0, 2, 12, 2); }
uint32_t RCC_64MHz(void) { return RCC_SetPLL(0, 2, 16, 2); }
uint32_t RCC_BootClock(void) { return RCC_64MHz(); }
uint32_t RCC_ResetClock(void) { return RCC_16MHz(); } // HSI16, the clock of a reset

//--------------------------------------------------------------------------------------------- PWR

void PWR_Reset(void) { NVIC_SystemReset(); }

void PWR_Sleep(PWR_SleepMode_t mode)
{
  RCC->APBENR1 |= RCC_APBENR1_PWREN;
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
  RCC->APBENR1 |= RCC_APBENR1_PWREN;
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS) | PWR_CR1_LPMS_0; // mode Stop 1
  PWR->SCR = 0x013Fu; // clear every wakeup flag
  // Stop leaves the system clock for HSISYS with the PLL and HSE off
  return RCC->CFGR & RCC_CFGR_SW;
}

// PLL and HSE keep their configuration through Stop, so the source only starts again
void PWR_StopExit(uint32_t sw)
{
  bool pll = sw == RCC_CFGR_SW_1;
  if(sw == RCC_CFGR_SW_0 || (pll && (RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC) == RCC_PLLCFGR_PLLSRC)) {
    RCC->CR |= RCC_CR_HSEON;
    while(!(RCC->CR & RCC_CR_HSERDY));
  }
  if(pll) {
    RCC->CR |= RCC_CR_PLLON;
    while(!(RCC->CR & RCC_CR_PLLRDY));
  }
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | sw;
  while((RCC->CFGR & RCC_CFGR_SWS) != (sw << RCC_CFGR_SWS_Pos));
}

void PWR_SetWakeup(PWR_WakeupPin_t pin, PWR_Edge_t edge)
{
  RCC->APBENR1 |= RCC_APBENR1_PWREN;
  PWR->CR3 |= PWR_CR3_EIWUL | (1u << pin);
  if(edge == PWR_Edge_Falling) PWR->CR4 |= (1u << pin);
  else PWR->CR4 &= ~(1u << pin);
}

status_t PWR_Shutdown(uint8_t wakeup_mask, uint8_t falling_mask)
{
  RCC->APBENR1 |= RCC_APBENR1_PWREN;
  unused(RCC->APBENR1);
  PWR->CR3 = (PWR->CR3 & ~0x3Fu) | (wakeup_mask & 0x3Fu);
  PWR->CR4 = (PWR->CR4 & ~0x3Fu) | (falling_mask & 0x3Fu);
  PWR->SCR = 0x013Fu; // clear the wakeup and standby flags, stale ones bounce right back
  PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS) | PWR_CR1_LPMS_2;
  SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
  __DSB();
  while(1) __WFI();
}

//-------------------------------------------------------------------------------------------- BKPR

void BKPR_Write(BKPR_t reg, uint32_t value)
{
  RCC->APBENR1 |= RCC_APBENR1_PWREN;
  PWR->CR1 |= PWR_CR1_DBP;
  // The backup registers live in `TAMP` on this family
  *((volatile uint32_t *)(TAMP_BASE + 0x100u + (4u * reg))) = value;
  PWR->CR1 &= ~PWR_CR1_DBP;
}

uint32_t BKPR_Read(BKPR_t reg)
{
  return *((volatile uint32_t *)(TAMP_BASE + 0x100u + (4u * reg)));
}

void BKP_DomainReset(void)
{
  if(!BOR_WasReset()) return; // only a power-on can corrupt the domain
  RCC->APBENR1 |= RCC_APBENR1_PWREN;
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
  RCC->APBENR1 |= RCC_APBENR1_DBGEN;
  DBG->APBFZ1 |= DBG_APB_FZ1_DBG_IWDG_STOP;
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
  // `BOR_EN` plus 2-bit rising and falling level fields:
  // the portable level is the register level plus one when enabled, `BOR_Level_1V7` otherwise.
  if(!(FLASH->OPTR & FLASH_OPTR_BOR_EN)) return BOR_Level_1V7;
  uint32_t lv = (FLASH->OPTR & FLASH_OPTR_BORR_LEV) >> FLASH_OPTR_BORR_LEV_Pos;
  return (BOR_Level_t)(lv + 1);
}

status_t BOR_SetLevel(BOR_Level_t level)
{
  if(level > BOR_Level_2V8) level = BOR_Level_2V8;
  if(BOR_GetLevel() == level) return OK; // no flash wear, no reset
  uint32_t optr = FLASH->OPTR;
  optr &= ~(FLASH_OPTR_BOR_EN | FLASH_OPTR_BORR_LEV | FLASH_OPTR_BORF_LEV);
  if(level != BOR_Level_1V7) {
    uint32_t lv = (uint32_t)level - 1; // portable `1..4` is register `0..3`
    optr |= FLASH_OPTR_BOR_EN;
    optr |= (lv << FLASH_OPTR_BORR_LEV_Pos) | (lv << FLASH_OPTR_BORF_LEV_Pos);
  }
  return FLASH_OptionWrite(&FLASH->OPTR, optr);
}

// No dedicated BOR flag on this family, a brown-out reports as `PWRRSTF`
bool BOR_WasReset(void) { return (rst_flags() & RCC_CSR_PWRRSTF) != 0; }

//-------------------------------------------------------------------------------------------------
