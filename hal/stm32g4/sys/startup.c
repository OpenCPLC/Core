// hal/stm32g4/sys/startup.c

#include "startup.h"

//---------------------------------------------------------------------------------- Linker symbols

extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;
extern uint32_t _estack;

extern void __libc_init_array(void);
extern int main(void);
extern void (* const VectorTable[])(void);

//-------------------------------------------------------------------------------- Default handlers

void Reset_Handler(void)
{
  SCB->VTOR = (uint32_t)VectorTable; // a bootloader hands over with its own table set
  uint32_t *src = &_sidata;
  uint32_t *dst = &_sdata;
  while(dst < &_edata) *dst++ = *src++;
  dst = &_sbss;
  while(dst < &_ebss) *dst++ = 0;
  SystemInit(); // FPU access on
  __libc_init_array();
  main();
  while(1);
}

void Default_Handler(void) { while(1); }

static void void_handler(void *arg) { unused(arg); }

//--------------------------------------------------------------------------------- Callbacks: EXTI

void (* volatile EXTI0_Cb)(void *) = void_handler;  void * volatile EXTI0_CbArg;
void (* volatile EXTI1_Cb)(void *) = void_handler;  void * volatile EXTI1_CbArg;
void (* volatile EXTI2_Cb)(void *) = void_handler;  void * volatile EXTI2_CbArg;
void (* volatile EXTI3_Cb)(void *) = void_handler;  void * volatile EXTI3_CbArg;
void (* volatile EXTI4_Cb)(void *) = void_handler;  void * volatile EXTI4_CbArg;
void (* volatile EXTI5_Cb)(void *) = void_handler;  void * volatile EXTI5_CbArg;
void (* volatile EXTI6_Cb)(void *) = void_handler;  void * volatile EXTI6_CbArg;
void (* volatile EXTI7_Cb)(void *) = void_handler;  void * volatile EXTI7_CbArg;
void (* volatile EXTI8_Cb)(void *) = void_handler;  void * volatile EXTI8_CbArg;
void (* volatile EXTI9_Cb)(void *) = void_handler;  void * volatile EXTI9_CbArg;
void (* volatile EXTI10_Cb)(void *) = void_handler; void * volatile EXTI10_CbArg;
void (* volatile EXTI11_Cb)(void *) = void_handler; void * volatile EXTI11_CbArg;
void (* volatile EXTI12_Cb)(void *) = void_handler; void * volatile EXTI12_CbArg;
void (* volatile EXTI13_Cb)(void *) = void_handler; void * volatile EXTI13_CbArg;
void (* volatile EXTI14_Cb)(void *) = void_handler; void * volatile EXTI14_CbArg;
void (* volatile EXTI15_Cb)(void *) = void_handler; void * volatile EXTI15_CbArg;

//---------------------------------------------------------------------------------- Callbacks: DMA

void (* volatile DMA_CH1_Cb)(void *) = void_handler;  void * volatile DMA_CH1_CbArg;
void (* volatile DMA_CH2_Cb)(void *) = void_handler;  void * volatile DMA_CH2_CbArg;
void (* volatile DMA_CH3_Cb)(void *) = void_handler;  void * volatile DMA_CH3_CbArg;
void (* volatile DMA_CH4_Cb)(void *) = void_handler;  void * volatile DMA_CH4_CbArg;
void (* volatile DMA_CH5_Cb)(void *) = void_handler;  void * volatile DMA_CH5_CbArg;
void (* volatile DMA_CH6_Cb)(void *) = void_handler;  void * volatile DMA_CH6_CbArg;
void (* volatile DMA_CH7_Cb)(void *) = void_handler;  void * volatile DMA_CH7_CbArg;
void (* volatile DMA_CH8_Cb)(void *) = void_handler;  void * volatile DMA_CH8_CbArg;
void (* volatile DMA_CH9_Cb)(void *) = void_handler;  void * volatile DMA_CH9_CbArg;
void (* volatile DMA_CH10_Cb)(void *) = void_handler; void * volatile DMA_CH10_CbArg;
void (* volatile DMA_CH11_Cb)(void *) = void_handler; void * volatile DMA_CH11_CbArg;
void (* volatile DMA_CH12_Cb)(void *) = void_handler; void * volatile DMA_CH12_CbArg;
void (* volatile DMA_CH13_Cb)(void *) = void_handler; void * volatile DMA_CH13_CbArg;
void (* volatile DMA_CH14_Cb)(void *) = void_handler; void * volatile DMA_CH14_CbArg;
void (* volatile DMA_CH15_Cb)(void *) = void_handler; void * volatile DMA_CH15_CbArg;
void (* volatile DMA_CH16_Cb)(void *) = void_handler; void * volatile DMA_CH16_CbArg;

//---------------------------------------------------------------------------------- Callbacks: TIM

void (* volatile TIM1_Cb)(void *) = void_handler;   void * volatile TIM1_CbArg;
void (* volatile TIM2_Cb)(void *) = void_handler;   void * volatile TIM2_CbArg;
void (* volatile TIM3_Cb)(void *) = void_handler;   void * volatile TIM3_CbArg;
void (* volatile TIM4_Cb)(void *) = void_handler;   void * volatile TIM4_CbArg;
void (* volatile TIM5_Cb)(void *) = void_handler;   void * volatile TIM5_CbArg;
void (* volatile TIM6_Cb)(void *) = void_handler;   void * volatile TIM6_CbArg;
void (* volatile TIM7_Cb)(void *) = void_handler;   void * volatile TIM7_CbArg;
void (* volatile TIM8_Cb)(void *) = void_handler;   void * volatile TIM8_CbArg;
void (* volatile TIM15_Cb)(void *) = void_handler;  void * volatile TIM15_CbArg;
void (* volatile TIM16_Cb)(void *) = void_handler;  void * volatile TIM16_CbArg;
void (* volatile TIM17_Cb)(void *) = void_handler;  void * volatile TIM17_CbArg;
void (* volatile TIM20_Cb)(void *) = void_handler;  void * volatile TIM20_CbArg;
void (* volatile LPTIM1_Cb)(void *) = void_handler; void * volatile LPTIM1_CbArg;

//--------------------------------------------------------------------------------- Callbacks: UART

void (* volatile USART1_Cb)(void *) = void_handler;  void * volatile USART1_CbArg;
void (* volatile USART2_Cb)(void *) = void_handler;  void * volatile USART2_CbArg;
void (* volatile USART3_Cb)(void *) = void_handler;  void * volatile USART3_CbArg;
void (* volatile UART4_Cb)(void *) = void_handler;   void * volatile UART4_CbArg;
void (* volatile UART5_Cb)(void *) = void_handler;   void * volatile UART5_CbArg;
void (* volatile LPUART1_Cb)(void *) = void_handler; void * volatile LPUART1_CbArg;

//---------------------------------------------------------------------------------- Callbacks: ADC

void (* volatile ADC_Cb)(void *) = void_handler; void * volatile ADC_CbArg;

//---------------------------------------------------------------------------------- Callbacks: I2C

void (* volatile I2C1_Cb)(void *) = void_handler; void * volatile I2C1_CbArg;
void (* volatile I2C1_ErrCb)(void *) = void_handler;
void (* volatile I2C2_Cb)(void *) = void_handler; void * volatile I2C2_CbArg;
void (* volatile I2C2_ErrCb)(void *) = void_handler;
void (* volatile I2C3_Cb)(void *) = void_handler; void * volatile I2C3_CbArg;
void (* volatile I2C3_ErrCb)(void *) = void_handler;
void (* volatile I2C4_Cb)(void *) = void_handler; void * volatile I2C4_CbArg;
void (* volatile I2C4_ErrCb)(void *) = void_handler;

//---------------------------------------------------------------------------------- Callbacks: SPI

void (* volatile SPI1_Cb)(void *) = void_handler; void * volatile SPI1_CbArg;
void (* volatile SPI2_Cb)(void *) = void_handler; void * volatile SPI2_CbArg;
void (* volatile SPI3_Cb)(void *) = void_handler; void * volatile SPI3_CbArg;

//---------------------------------------------------------------------------------- Callbacks: USB

void (* volatile USB_Cb)(void *) = void_handler; void * volatile USB_CbArg;

//----------------------------------------------------------------------- Weak IRQ handlers: System

STARTUP_WEAK void NMI_Handler(void) { Default_Handler(); }
void HardFault_Handler(void); // weak beside `panic`, which a fault ends in
STARTUP_WEAK void MemManage_Handler(void) { Default_Handler(); }
STARTUP_WEAK void BusFault_Handler(void) { Default_Handler(); }
STARTUP_WEAK void UsageFault_Handler(void) { Default_Handler(); }
STARTUP_WEAK void SVC_Handler(void) { Default_Handler(); }
STARTUP_WEAK void DebugMon_Handler(void) { Default_Handler(); }
STARTUP_WEAK void PendSV_Handler(void) { Default_Handler(); }
STARTUP_WEAK void SysTick_Handler(void) { Default_Handler(); }

//----------------------------------------------------------------------- Weak IRQ handlers: Simple

STARTUP_WEAK void WWDG_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void PVD_PVM_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void RTC_TAMP_LSECSS_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void RTC_WKUP_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FLASH_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void RCC_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void USB_HP_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FDCAN1_IT0_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FDCAN1_IT1_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void TIM1_CC_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void RTC_Alarm_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void USBWakeUp_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void TIM8_BRK_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void TIM8_TRG_COM_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void TIM8_CC_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void ADC3_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FMC_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void ADC4_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void ADC5_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void UCPD1_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void COMP1_2_3_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void COMP4_5_6_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void COMP7_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void HRTIM1_Master_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void HRTIM1_TIMA_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void HRTIM1_TIMB_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void HRTIM1_TIMC_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void HRTIM1_TIMD_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void HRTIM1_TIME_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void HRTIM1_FLT_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void HRTIM1_TIMF_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void CRS_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void SAI1_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void TIM20_BRK_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void TIM20_TRG_COM_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void TIM20_CC_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FPU_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void SPI4_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FDCAN2_IT0_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FDCAN2_IT1_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FDCAN3_IT0_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FDCAN3_IT1_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void RNG_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void DMAMUX_OVR_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void QUADSPI_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void CORDIC_IRQHandler(void) { Default_Handler(); }
STARTUP_WEAK void FMAC_IRQHandler(void) { Default_Handler(); }

//------------------------------------------------------------------------- Weak IRQ handlers: EXTI

STARTUP_WEAK void EXTI0_IRQHandler(void)
{
  EXTI->PR1 = EXTI_PR1_PIF0;
  EXTI0_Cb(EXTI0_CbArg);
}

STARTUP_WEAK void EXTI1_IRQHandler(void)
{
  EXTI->PR1 = EXTI_PR1_PIF1;
  EXTI1_Cb(EXTI1_CbArg);
}

STARTUP_WEAK void EXTI2_IRQHandler(void)
{
  EXTI->PR1 = EXTI_PR1_PIF2;
  EXTI2_Cb(EXTI2_CbArg);
}

STARTUP_WEAK void EXTI3_IRQHandler(void)
{
  EXTI->PR1 = EXTI_PR1_PIF3;
  EXTI3_Cb(EXTI3_CbArg);
}

STARTUP_WEAK void EXTI4_IRQHandler(void)
{
  EXTI->PR1 = EXTI_PR1_PIF4;
  EXTI4_Cb(EXTI4_CbArg);
}

STARTUP_WEAK void EXTI9_5_IRQHandler(void)
{
  if(EXTI->PR1 & EXTI_PR1_PIF5) { EXTI->PR1 = EXTI_PR1_PIF5; EXTI5_Cb(EXTI5_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF6) { EXTI->PR1 = EXTI_PR1_PIF6; EXTI6_Cb(EXTI6_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF7) { EXTI->PR1 = EXTI_PR1_PIF7; EXTI7_Cb(EXTI7_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF8) { EXTI->PR1 = EXTI_PR1_PIF8; EXTI8_Cb(EXTI8_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF9) { EXTI->PR1 = EXTI_PR1_PIF9; EXTI9_Cb(EXTI9_CbArg); }
}

STARTUP_WEAK void EXTI15_10_IRQHandler(void)
{
  if(EXTI->PR1 & EXTI_PR1_PIF10) { EXTI->PR1 = EXTI_PR1_PIF10; EXTI10_Cb(EXTI10_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF11) { EXTI->PR1 = EXTI_PR1_PIF11; EXTI11_Cb(EXTI11_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF12) { EXTI->PR1 = EXTI_PR1_PIF12; EXTI12_Cb(EXTI12_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF13) { EXTI->PR1 = EXTI_PR1_PIF13; EXTI13_Cb(EXTI13_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF14) { EXTI->PR1 = EXTI_PR1_PIF14; EXTI14_Cb(EXTI14_CbArg); }
  if(EXTI->PR1 & EXTI_PR1_PIF15) { EXTI->PR1 = EXTI_PR1_PIF15; EXTI15_Cb(EXTI15_CbArg); }
}

//-------------------------------------------------------------------------- Weak IRQ handlers: DMA

STARTUP_WEAK void DMA1_Channel1_IRQHandler(void) { DMA_CH1_Cb(DMA_CH1_CbArg); }
STARTUP_WEAK void DMA1_Channel2_IRQHandler(void) { DMA_CH2_Cb(DMA_CH2_CbArg); }
STARTUP_WEAK void DMA1_Channel3_IRQHandler(void) { DMA_CH3_Cb(DMA_CH3_CbArg); }
STARTUP_WEAK void DMA1_Channel4_IRQHandler(void) { DMA_CH4_Cb(DMA_CH4_CbArg); }
STARTUP_WEAK void DMA1_Channel5_IRQHandler(void) { DMA_CH5_Cb(DMA_CH5_CbArg); }
STARTUP_WEAK void DMA1_Channel6_IRQHandler(void) { DMA_CH6_Cb(DMA_CH6_CbArg); }
STARTUP_WEAK void DMA1_Channel7_IRQHandler(void) { DMA_CH7_Cb(DMA_CH7_CbArg); }
STARTUP_WEAK void DMA1_Channel8_IRQHandler(void) { DMA_CH8_Cb(DMA_CH8_CbArg); }
STARTUP_WEAK void DMA2_Channel1_IRQHandler(void) { DMA_CH9_Cb(DMA_CH9_CbArg); }
STARTUP_WEAK void DMA2_Channel2_IRQHandler(void) { DMA_CH10_Cb(DMA_CH10_CbArg); }
STARTUP_WEAK void DMA2_Channel3_IRQHandler(void) { DMA_CH11_Cb(DMA_CH11_CbArg); }
STARTUP_WEAK void DMA2_Channel4_IRQHandler(void) { DMA_CH12_Cb(DMA_CH12_CbArg); }
STARTUP_WEAK void DMA2_Channel5_IRQHandler(void) { DMA_CH13_Cb(DMA_CH13_CbArg); }
STARTUP_WEAK void DMA2_Channel6_IRQHandler(void) { DMA_CH14_Cb(DMA_CH14_CbArg); }
STARTUP_WEAK void DMA2_Channel7_IRQHandler(void) { DMA_CH15_Cb(DMA_CH15_CbArg); }
STARTUP_WEAK void DMA2_Channel8_IRQHandler(void) { DMA_CH16_Cb(DMA_CH16_CbArg); }

//-------------------------------------------------------------------------- Weak IRQ handlers: TIM

// The break vector of TIM1 serves TIM15, and its update vector TIM16 too
STARTUP_WEAK void TIM1_BRK_TIM15_IRQHandler(void) { TIM15_Cb(TIM15_CbArg); }

STARTUP_WEAK void TIM1_UP_TIM16_IRQHandler(void)
{
  TIM1_Cb(TIM1_CbArg);
  TIM16_Cb(TIM16_CbArg);
}

STARTUP_WEAK void TIM1_TRG_COM_TIM17_IRQHandler(void) { TIM17_Cb(TIM17_CbArg); }
STARTUP_WEAK void TIM2_IRQHandler(void) { TIM2_Cb(TIM2_CbArg); }
STARTUP_WEAK void TIM3_IRQHandler(void) { TIM3_Cb(TIM3_CbArg); }
STARTUP_WEAK void TIM4_IRQHandler(void) { TIM4_Cb(TIM4_CbArg); }
STARTUP_WEAK void TIM5_IRQHandler(void) { TIM5_Cb(TIM5_CbArg); }
STARTUP_WEAK void TIM6_DAC_IRQHandler(void) { TIM6_Cb(TIM6_CbArg); }
STARTUP_WEAK void TIM7_DAC_IRQHandler(void) { TIM7_Cb(TIM7_CbArg); }
STARTUP_WEAK void TIM8_UP_IRQHandler(void) { TIM8_Cb(TIM8_CbArg); }
STARTUP_WEAK void TIM20_UP_IRQHandler(void) { TIM20_Cb(TIM20_CbArg); }
STARTUP_WEAK void LPTIM1_IRQHandler(void) { LPTIM1_Cb(LPTIM1_CbArg); }

//------------------------------------------------------------------------- Weak IRQ handlers: UART

STARTUP_WEAK void USART1_IRQHandler(void) { USART1_Cb(USART1_CbArg); }
STARTUP_WEAK void USART2_IRQHandler(void) { USART2_Cb(USART2_CbArg); }
STARTUP_WEAK void USART3_IRQHandler(void) { USART3_Cb(USART3_CbArg); }
STARTUP_WEAK void UART4_IRQHandler(void) { UART4_Cb(UART4_CbArg); }
STARTUP_WEAK void UART5_IRQHandler(void) { UART5_Cb(UART5_CbArg); }
STARTUP_WEAK void LPUART1_IRQHandler(void) { LPUART1_Cb(LPUART1_CbArg); }

//-------------------------------------------------------------------------- Weak IRQ handlers: ADC

STARTUP_WEAK void ADC1_2_IRQHandler(void) { ADC_Cb(ADC_CbArg); }

//-------------------------------------------------------------------------- Weak IRQ handlers: I2C

STARTUP_WEAK void I2C1_EV_IRQHandler(void) { I2C1_Cb(I2C1_CbArg); }
STARTUP_WEAK void I2C1_ER_IRQHandler(void) { I2C1_ErrCb(I2C1_CbArg); }
STARTUP_WEAK void I2C2_EV_IRQHandler(void) { I2C2_Cb(I2C2_CbArg); }
STARTUP_WEAK void I2C2_ER_IRQHandler(void) { I2C2_ErrCb(I2C2_CbArg); }
STARTUP_WEAK void I2C3_EV_IRQHandler(void) { I2C3_Cb(I2C3_CbArg); }
STARTUP_WEAK void I2C3_ER_IRQHandler(void) { I2C3_ErrCb(I2C3_CbArg); }
STARTUP_WEAK void I2C4_EV_IRQHandler(void) { I2C4_Cb(I2C4_CbArg); }
STARTUP_WEAK void I2C4_ER_IRQHandler(void) { I2C4_ErrCb(I2C4_CbArg); }

//-------------------------------------------------------------------------- Weak IRQ handlers: SPI

STARTUP_WEAK void SPI1_IRQHandler(void) { SPI1_Cb(SPI1_CbArg); }
STARTUP_WEAK void SPI2_IRQHandler(void) { SPI2_Cb(SPI2_CbArg); }
STARTUP_WEAK void SPI3_IRQHandler(void) { SPI3_Cb(SPI3_CbArg); }

//-------------------------------------------------------------------------- Weak IRQ handlers: USB

STARTUP_WEAK void USB_LP_IRQHandler(void) { USB_Cb(USB_CbArg); }

//------------------------------------------------------------------------------------ Vector table

__attribute__((section(".isr_vector")))
void (* const VectorTable[])(void) = {
  (void (*)(void))(&_estack),
  Reset_Handler,
  NMI_Handler,
  HardFault_Handler,
  MemManage_Handler,
  BusFault_Handler,
  UsageFault_Handler,
  0, 0, 0, 0,
  SVC_Handler,
  DebugMon_Handler,
  0,
  PendSV_Handler,
  SysTick_Handler,
  // External interrupts
  WWDG_IRQHandler,                // 0
  PVD_PVM_IRQHandler,             // 1
  RTC_TAMP_LSECSS_IRQHandler,     // 2
  RTC_WKUP_IRQHandler,            // 3
  FLASH_IRQHandler,               // 4
  RCC_IRQHandler,                 // 5
  EXTI0_IRQHandler,               // 6
  EXTI1_IRQHandler,               // 7
  EXTI2_IRQHandler,               // 8
  EXTI3_IRQHandler,               // 9
  EXTI4_IRQHandler,               // 10
  DMA1_Channel1_IRQHandler,       // 11
  DMA1_Channel2_IRQHandler,       // 12
  DMA1_Channel3_IRQHandler,       // 13
  DMA1_Channel4_IRQHandler,       // 14
  DMA1_Channel5_IRQHandler,       // 15
  DMA1_Channel6_IRQHandler,       // 16
  DMA1_Channel7_IRQHandler,       // 17
  ADC1_2_IRQHandler,              // 18
  USB_HP_IRQHandler,              // 19
  USB_LP_IRQHandler,              // 20
  FDCAN1_IT0_IRQHandler,          // 21
  FDCAN1_IT1_IRQHandler,          // 22
  EXTI9_5_IRQHandler,             // 23
  TIM1_BRK_TIM15_IRQHandler,      // 24
  TIM1_UP_TIM16_IRQHandler,       // 25
  TIM1_TRG_COM_TIM17_IRQHandler,  // 26
  TIM1_CC_IRQHandler,             // 27
  TIM2_IRQHandler,                // 28
  TIM3_IRQHandler,                // 29
  TIM4_IRQHandler,                // 30
  I2C1_EV_IRQHandler,             // 31
  I2C1_ER_IRQHandler,             // 32
  I2C2_EV_IRQHandler,             // 33
  I2C2_ER_IRQHandler,             // 34
  SPI1_IRQHandler,                // 35
  SPI2_IRQHandler,                // 36
  USART1_IRQHandler,              // 37
  USART2_IRQHandler,              // 38
  USART3_IRQHandler,              // 39
  EXTI15_10_IRQHandler,           // 40
  RTC_Alarm_IRQHandler,           // 41
  USBWakeUp_IRQHandler,           // 42
  TIM8_BRK_IRQHandler,            // 43
  TIM8_UP_IRQHandler,             // 44
  TIM8_TRG_COM_IRQHandler,        // 45
  TIM8_CC_IRQHandler,             // 46
  ADC3_IRQHandler,                // 47
  FMC_IRQHandler,                 // 48
  LPTIM1_IRQHandler,              // 49
  TIM5_IRQHandler,                // 50
  SPI3_IRQHandler,                // 51
  UART4_IRQHandler,               // 52
  UART5_IRQHandler,               // 53
  TIM6_DAC_IRQHandler,            // 54
  TIM7_DAC_IRQHandler,            // 55
  DMA2_Channel1_IRQHandler,       // 56
  DMA2_Channel2_IRQHandler,       // 57
  DMA2_Channel3_IRQHandler,       // 58
  DMA2_Channel4_IRQHandler,       // 59
  DMA2_Channel5_IRQHandler,       // 60
  ADC4_IRQHandler,                // 61
  ADC5_IRQHandler,                // 62
  UCPD1_IRQHandler,               // 63
  COMP1_2_3_IRQHandler,           // 64
  COMP4_5_6_IRQHandler,           // 65
  COMP7_IRQHandler,               // 66
  HRTIM1_Master_IRQHandler,       // 67
  HRTIM1_TIMA_IRQHandler,         // 68
  HRTIM1_TIMB_IRQHandler,         // 69
  HRTIM1_TIMC_IRQHandler,         // 70
  HRTIM1_TIMD_IRQHandler,         // 71
  HRTIM1_TIME_IRQHandler,         // 72
  HRTIM1_FLT_IRQHandler,          // 73
  HRTIM1_TIMF_IRQHandler,         // 74
  CRS_IRQHandler,                 // 75
  SAI1_IRQHandler,                // 76
  TIM20_BRK_IRQHandler,           // 77
  TIM20_UP_IRQHandler,            // 78
  TIM20_TRG_COM_IRQHandler,       // 79
  TIM20_CC_IRQHandler,            // 80
  FPU_IRQHandler,                 // 81
  I2C4_EV_IRQHandler,             // 82
  I2C4_ER_IRQHandler,             // 83
  SPI4_IRQHandler,                // 84
  0,                              // 85
  FDCAN2_IT0_IRQHandler,          // 86
  FDCAN2_IT1_IRQHandler,          // 87
  FDCAN3_IT0_IRQHandler,          // 88
  FDCAN3_IT1_IRQHandler,          // 89
  RNG_IRQHandler,                 // 90
  LPUART1_IRQHandler,             // 91
  I2C3_EV_IRQHandler,             // 92
  I2C3_ER_IRQHandler,             // 93
  DMAMUX_OVR_IRQHandler,          // 94
  QUADSPI_IRQHandler,             // 95
  DMA1_Channel8_IRQHandler,       // 96
  DMA2_Channel6_IRQHandler,       // 97
  DMA2_Channel7_IRQHandler,       // 98
  DMA2_Channel8_IRQHandler,       // 99
  CORDIC_IRQHandler,              // 100
  FMAC_IRQHandler,                // 101
};

//-------------------------------------------------------------------------------------------------
