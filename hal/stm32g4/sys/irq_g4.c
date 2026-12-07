// hal/stm32g4/sys/irq_g4.c

#include "irq.h"

#include "startup.h"

#define IRQ_PRIORITY_GROUP 5 // 2 bits preempt, 2 bits sub

// Capture/compare flags of channels 1 to 4
#define IRQ_TIM_CCIF (TIM_SR_CC1IF | TIM_SR_CC2IF | TIM_SR_CC3IF | TIM_SR_CC4IF)

//---------------------------------------------------------------------------------------- Priority

void IRQ_Init(void)
{
  NVIC_SetPriorityGrouping(IRQ_PRIORITY_GROUP);
}

static inline uint32_t encode_priority(IRQ_Priority_t prio)
{
  uint8_t preempt = prio >> 2;
  uint8_t sub = prio & 0x03;
  return NVIC_EncodePriority(NVIC_GetPriorityGrouping(), preempt, sub);
}

void IRQ_SetPriority(IRQn_Type irq, IRQ_Priority_t priority)
{
  NVIC_SetPriority(irq, encode_priority(priority));
}

//--------------------------------------------------------------------------------------------- TIM

static IRQn_Type irq_get_tim(void *tim)
{
  switch((uint32_t)tim) {
    case (uint32_t)TIM1:   return TIM1_UP_TIM16_IRQn;
    case (uint32_t)TIM2:   return TIM2_IRQn;
    case (uint32_t)TIM3:   return TIM3_IRQn;
    case (uint32_t)TIM4:   return TIM4_IRQn;
    case (uint32_t)TIM5:   return TIM5_IRQn;
    case (uint32_t)TIM6:   return TIM6_DAC_IRQn;
    case (uint32_t)TIM7:   return TIM7_DAC_IRQn;
    case (uint32_t)TIM8:   return TIM8_UP_IRQn;
    case (uint32_t)TIM15:  return TIM1_BRK_TIM15_IRQn;
    case (uint32_t)TIM16:  return TIM1_UP_TIM16_IRQn;
    case (uint32_t)TIM17:  return TIM1_TRG_COM_TIM17_IRQn;
    case (uint32_t)TIM20:  return TIM20_UP_IRQn;
    case (uint32_t)LPTIM1: return LPTIM1_IRQn;
    default: return IRQ_Invalid;
  }
}

static void irq_set_tim(void *tim, IRQ_Handler_t handler, void *object)
{
  switch((uint32_t)tim) {
    case (uint32_t)TIM1:   TIM1_Cb   = handler; TIM1_CbArg   = object; break;
    case (uint32_t)TIM2:   TIM2_Cb   = handler; TIM2_CbArg   = object; break;
    case (uint32_t)TIM3:   TIM3_Cb   = handler; TIM3_CbArg   = object; break;
    case (uint32_t)TIM4:   TIM4_Cb   = handler; TIM4_CbArg   = object; break;
    case (uint32_t)TIM5:   TIM5_Cb   = handler; TIM5_CbArg   = object; break;
    case (uint32_t)TIM6:   TIM6_Cb   = handler; TIM6_CbArg   = object; break;
    case (uint32_t)TIM7:   TIM7_Cb   = handler; TIM7_CbArg   = object; break;
    case (uint32_t)TIM8:   TIM8_Cb   = handler; TIM8_CbArg   = object; break;
    case (uint32_t)TIM15:  TIM15_Cb  = handler; TIM15_CbArg  = object; break;
    case (uint32_t)TIM16:  TIM16_Cb  = handler; TIM16_CbArg  = object; break;
    case (uint32_t)TIM17:  TIM17_Cb  = handler; TIM17_CbArg  = object; break;
    case (uint32_t)TIM20:  TIM20_Cb  = handler; TIM20_CbArg  = object; break;
    case (uint32_t)LPTIM1: LPTIM1_Cb = handler; LPTIM1_CbArg = object; break;
    default: break;
  }
}

void IRQ_EnableTIM(TIM_TypeDef *tim, IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  IRQn_Type irq = irq_get_tim(tim);
  if(irq == IRQ_Invalid) return;
  irq_set_tim(tim, handler, object);
  NVIC_SetPriority(irq, encode_priority(priority));
  NVIC_EnableIRQ(irq);
}

void IRQ_DisableTIM(TIM_TypeDef *tim)
{
  IRQn_Type irq = irq_get_tim(tim);
  if(irq == IRQ_Invalid) return;
  NVIC_DisableIRQ(irq);
}

void IRQ_ClearPendingTIM(TIM_TypeDef *tim)
{
  IRQn_Type irq = irq_get_tim(tim);
  if(irq == IRQ_Invalid) return;
  NVIC_ClearPendingIRQ(irq);
}

// Capture/compare vectors of the advanced timers: one callback per vector, compare flags
// cleared before the call so the handler stays pure logic.
static IRQ_Handler_t TIM1CC_Cb;
static void *TIM1CC_CbArg;
static IRQ_Handler_t TIM8CC_Cb;
static void *TIM8CC_CbArg;
static IRQ_Handler_t TIM20CC_Cb;
static void *TIM20CC_CbArg;

void TIM1_CC_IRQHandler(void)
{
  TIM1->SR = ~IRQ_TIM_CCIF;
  if(TIM1CC_Cb) TIM1CC_Cb(TIM1CC_CbArg);
}

void TIM8_CC_IRQHandler(void)
{
  TIM8->SR = ~IRQ_TIM_CCIF;
  if(TIM8CC_Cb) TIM8CC_Cb(TIM8CC_CbArg);
}

void TIM20_CC_IRQHandler(void)
{
  TIM20->SR = ~IRQ_TIM_CCIF;
  if(TIM20CC_Cb) TIM20CC_Cb(TIM20CC_CbArg);
}

void IRQ_EnableTIMCC(TIM_TypeDef *tim, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object)
{
  IRQn_Type irq;
  switch((uint32_t)tim) {
    case (uint32_t)TIM1:  TIM1CC_Cb  = handler; TIM1CC_CbArg  = object; irq = TIM1_CC_IRQn; break;
    case (uint32_t)TIM8:  TIM8CC_Cb  = handler; TIM8CC_CbArg  = object; irq = TIM8_CC_IRQn; break;
    case (uint32_t)TIM20: TIM20CC_Cb = handler; TIM20CC_CbArg = object; irq = TIM20_CC_IRQn; break;
    default: return;
  }
  NVIC_SetPriority(irq, encode_priority(priority));
  NVIC_EnableIRQ(irq);
}

//-------------------------------------------------------------------------------------------- UART

static IRQn_Type irq_get_uart(void *uart)
{
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  return USART1_IRQn;
    case (uint32_t)USART2:  return USART2_IRQn;
    case (uint32_t)USART3:  return USART3_IRQn;
    case (uint32_t)UART4:   return UART4_IRQn;
    case (uint32_t)UART5:   return UART5_IRQn;
    case (uint32_t)LPUART1: return LPUART1_IRQn;
    default: return IRQ_Invalid;
  }
}

static void irq_set_uart(void *uart, IRQ_Handler_t handler, void *object)
{
  switch((uint32_t)uart) {
    case (uint32_t)USART1:  USART1_Cb  = handler; USART1_CbArg  = object; break;
    case (uint32_t)USART2:  USART2_Cb  = handler; USART2_CbArg  = object; break;
    case (uint32_t)USART3:  USART3_Cb  = handler; USART3_CbArg  = object; break;
    case (uint32_t)UART4:   UART4_Cb   = handler; UART4_CbArg   = object; break;
    case (uint32_t)UART5:   UART5_Cb   = handler; UART5_CbArg   = object; break;
    case (uint32_t)LPUART1: LPUART1_Cb = handler; LPUART1_CbArg = object; break;
    default: break;
  }
}

void IRQ_EnableUART(USART_TypeDef *uart, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object)
{
  IRQn_Type irq = irq_get_uart(uart);
  if(irq == IRQ_Invalid) return;
  irq_set_uart(uart, handler, object);
  NVIC_SetPriority(irq, encode_priority(priority));
  NVIC_EnableIRQ(irq);
}

void IRQ_DisableUART(USART_TypeDef *uart)
{
  IRQn_Type irq = irq_get_uart(uart);
  if(irq == IRQ_Invalid) return;
  NVIC_DisableIRQ(irq);
}

void IRQ_ClearPendingUART(USART_TypeDef *uart)
{
  IRQn_Type irq = irq_get_uart(uart);
  if(irq == IRQ_Invalid) return;
  NVIC_ClearPendingIRQ(irq);
}

//--------------------------------------------------------------------------------------------- I2C

static IRQn_Type irq_get_i2c_ev(void *i2c)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1: return I2C1_EV_IRQn;
    case (uint32_t)I2C2: return I2C2_EV_IRQn;
    case (uint32_t)I2C3: return I2C3_EV_IRQn;
    case (uint32_t)I2C4: return I2C4_EV_IRQn;
    default: return IRQ_Invalid;
  }
}

static IRQn_Type irq_get_i2c_er(void *i2c)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1: return I2C1_ER_IRQn;
    case (uint32_t)I2C2: return I2C2_ER_IRQn;
    case (uint32_t)I2C3: return I2C3_ER_IRQn;
    case (uint32_t)I2C4: return I2C4_ER_IRQn;
    default: return IRQ_Invalid;
  }
}

static void irq_set_i2c(void *i2c, IRQ_Handler_t event, IRQ_Handler_t error, void *object)
{
  switch((uint32_t)i2c) {
    case (uint32_t)I2C1:
      I2C1_Cb = event; I2C1_CbArg = object;
      if(error) I2C1_ErrCb = error;
      break;
    case (uint32_t)I2C2:
      I2C2_Cb = event; I2C2_CbArg = object;
      if(error) I2C2_ErrCb = error;
      break;
    case (uint32_t)I2C3:
      I2C3_Cb = event; I2C3_CbArg = object;
      if(error) I2C3_ErrCb = error;
      break;
    case (uint32_t)I2C4:
      I2C4_Cb = event; I2C4_CbArg = object;
      if(error) I2C4_ErrCb = error;
      break;
    default:
      break;
  }
}

void IRQ_EnableI2C(I2C_TypeDef *i2c, IRQ_Priority_t priority, IRQ_Handler_t event,
  IRQ_Handler_t error, void *object)
{
  IRQn_Type ev = irq_get_i2c_ev(i2c);
  IRQn_Type er = irq_get_i2c_er(i2c);
  if(ev == IRQ_Invalid) return;
  irq_set_i2c(i2c, event, error, object);
  uint32_t prio = encode_priority(priority);
  NVIC_SetPriority(ev, prio);
  NVIC_EnableIRQ(ev);
  if(error && er != IRQ_Invalid) {
    NVIC_SetPriority(er, prio);
    NVIC_EnableIRQ(er);
  }
}

void IRQ_DisableI2C(I2C_TypeDef *i2c)
{
  IRQn_Type ev = irq_get_i2c_ev(i2c);
  IRQn_Type er = irq_get_i2c_er(i2c);
  if(ev != IRQ_Invalid) NVIC_DisableIRQ(ev);
  if(er != IRQ_Invalid) NVIC_DisableIRQ(er);
}

void IRQ_ClearPendingI2C(I2C_TypeDef *i2c)
{
  IRQn_Type ev = irq_get_i2c_ev(i2c);
  IRQn_Type er = irq_get_i2c_er(i2c);
  if(ev != IRQ_Invalid) NVIC_ClearPendingIRQ(ev);
  if(er != IRQ_Invalid) NVIC_ClearPendingIRQ(er);
}

//--------------------------------------------------------------------------------------------- SPI

static IRQn_Type irq_get_spi(void *spi)
{
  switch((uint32_t)spi) {
    case (uint32_t)SPI1: return SPI1_IRQn;
    case (uint32_t)SPI2: return SPI2_IRQn;
    case (uint32_t)SPI3: return SPI3_IRQn;
    default: return IRQ_Invalid;
  }
}

static void irq_set_spi(void *spi, IRQ_Handler_t handler, void *object)
{
  switch((uint32_t)spi) {
    case (uint32_t)SPI1: SPI1_Cb = handler; SPI1_CbArg = object; break;
    case (uint32_t)SPI2: SPI2_Cb = handler; SPI2_CbArg = object; break;
    case (uint32_t)SPI3: SPI3_Cb = handler; SPI3_CbArg = object; break;
    default: break;
  }
}

void IRQ_EnableSPI(SPI_TypeDef *spi, IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  IRQn_Type irq = irq_get_spi(spi);
  if(irq == IRQ_Invalid) return;
  irq_set_spi(spi, handler, object);
  NVIC_SetPriority(irq, encode_priority(priority));
  NVIC_EnableIRQ(irq);
}

void IRQ_DisableSPI(SPI_TypeDef *spi)
{
  IRQn_Type irq = irq_get_spi(spi);
  if(irq == IRQ_Invalid) return;
  NVIC_DisableIRQ(irq);
}

void IRQ_ClearPendingSPI(SPI_TypeDef *spi)
{
  IRQn_Type irq = irq_get_spi(spi);
  if(irq == IRQ_Invalid) return;
  NVIC_ClearPendingIRQ(irq);
}

//--------------------------------------------------------------------------------------------- ADC

// ADC1, the converter of Core, shares its vector with ADC2
void IRQ_EnableADC(IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  ADC_Cb = handler;
  ADC_CbArg = object;
  NVIC_SetPriority(ADC1_2_IRQn, encode_priority(priority));
  NVIC_EnableIRQ(ADC1_2_IRQn);
}

void IRQ_DisableADC(void) { NVIC_DisableIRQ(ADC1_2_IRQn); }
void IRQ_ClearPendingADC(void) { NVIC_ClearPendingIRQ(ADC1_2_IRQn); }

//--------------------------------------------------------------------------------------------- USB

void IRQ_EnableUSB(IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  USB_Cb = handler;
  USB_CbArg = object;
  // Single-buffer endpoints use only `USB_LP_IRQn`
  NVIC_SetPriority(USB_LP_IRQn, encode_priority(priority));
  NVIC_EnableIRQ(USB_LP_IRQn);
}

void IRQ_DisableUSB(void) { NVIC_DisableIRQ(USB_LP_IRQn); }
void IRQ_ClearPendingUSB(void) { NVIC_ClearPendingIRQ(USB_LP_IRQn); }

//--------------------------------------------------------------------------------------------- DMA

// Vectors of the channels, with DMA1 channel 8 and DMA2 channels 6 to 8 placed apart
static const IRQn_Type DMA_IRQ_MAP[] = {
  [DMA_CH1]  = DMA1_Channel1_IRQn,
  [DMA_CH2]  = DMA1_Channel2_IRQn,
  [DMA_CH3]  = DMA1_Channel3_IRQn,
  [DMA_CH4]  = DMA1_Channel4_IRQn,
  [DMA_CH5]  = DMA1_Channel5_IRQn,
  [DMA_CH6]  = DMA1_Channel6_IRQn,
  [DMA_CH7]  = DMA1_Channel7_IRQn,
  [DMA_CH8]  = DMA1_Channel8_IRQn,
  [DMA_CH9]  = DMA2_Channel1_IRQn,
  [DMA_CH10] = DMA2_Channel2_IRQn,
  [DMA_CH11] = DMA2_Channel3_IRQn,
  [DMA_CH12] = DMA2_Channel4_IRQn,
  [DMA_CH13] = DMA2_Channel5_IRQn,
  [DMA_CH14] = DMA2_Channel6_IRQn,
  [DMA_CH15] = DMA2_Channel7_IRQn,
  [DMA_CH16] = DMA2_Channel8_IRQn,
};

static IRQn_Type irq_get_dma(DMA_CHx_t channel)
{
  if(channel < DMA_CH1 || channel > DMA_CH16) return IRQ_Invalid;
  return DMA_IRQ_MAP[channel];
}

static void irq_set_dma(DMA_CHx_t channel, IRQ_Handler_t handler, void *object)
{
  switch(channel) {
    case DMA_CH1:  DMA_CH1_Cb  = handler; DMA_CH1_CbArg  = object; break;
    case DMA_CH2:  DMA_CH2_Cb  = handler; DMA_CH2_CbArg  = object; break;
    case DMA_CH3:  DMA_CH3_Cb  = handler; DMA_CH3_CbArg  = object; break;
    case DMA_CH4:  DMA_CH4_Cb  = handler; DMA_CH4_CbArg  = object; break;
    case DMA_CH5:  DMA_CH5_Cb  = handler; DMA_CH5_CbArg  = object; break;
    case DMA_CH6:  DMA_CH6_Cb  = handler; DMA_CH6_CbArg  = object; break;
    case DMA_CH7:  DMA_CH7_Cb  = handler; DMA_CH7_CbArg  = object; break;
    case DMA_CH8:  DMA_CH8_Cb  = handler; DMA_CH8_CbArg  = object; break;
    case DMA_CH9:  DMA_CH9_Cb  = handler; DMA_CH9_CbArg  = object; break;
    case DMA_CH10: DMA_CH10_Cb = handler; DMA_CH10_CbArg = object; break;
    case DMA_CH11: DMA_CH11_Cb = handler; DMA_CH11_CbArg = object; break;
    case DMA_CH12: DMA_CH12_Cb = handler; DMA_CH12_CbArg = object; break;
    case DMA_CH13: DMA_CH13_Cb = handler; DMA_CH13_CbArg = object; break;
    case DMA_CH14: DMA_CH14_Cb = handler; DMA_CH14_CbArg = object; break;
    case DMA_CH15: DMA_CH15_Cb = handler; DMA_CH15_CbArg = object; break;
    case DMA_CH16: DMA_CH16_Cb = handler; DMA_CH16_CbArg = object; break;
    default: break;
  }
}

void IRQ_EnableDMA(DMA_CHx_t channel, IRQ_Priority_t priority,
  IRQ_Handler_t handler, void *object)
{
  IRQn_Type irq = irq_get_dma(channel);
  if(irq == IRQ_Invalid) return;
  irq_set_dma(channel, handler, object);
  NVIC_SetPriority(irq, encode_priority(priority));
  NVIC_EnableIRQ(irq);
}

void IRQ_DisableDMA(DMA_CHx_t channel)
{
  IRQn_Type irq = irq_get_dma(channel);
  if(irq == IRQ_Invalid) return;
  NVIC_DisableIRQ(irq);
}

void IRQ_ClearPendingDMA(DMA_CHx_t channel)
{
  IRQn_Type irq = irq_get_dma(channel);
  if(irq == IRQ_Invalid) return;
  NVIC_ClearPendingIRQ(irq);
}

//-------------------------------------------------------------------------------------------- EXTI

static IRQn_Type irq_get_exti(uint8_t line)
{
  if(line <= 4) return (IRQn_Type)(EXTI0_IRQn + line);
  if(line <= 9) return EXTI9_5_IRQn;
  if(line <= 15) return EXTI15_10_IRQn;
  return IRQ_Invalid;
}

static void irq_set_exti(uint8_t line, IRQ_Handler_t handler, void *object)
{
  switch(line) {
    case 0:  EXTI0_Cb  = handler; EXTI0_CbArg  = object; break;
    case 1:  EXTI1_Cb  = handler; EXTI1_CbArg  = object; break;
    case 2:  EXTI2_Cb  = handler; EXTI2_CbArg  = object; break;
    case 3:  EXTI3_Cb  = handler; EXTI3_CbArg  = object; break;
    case 4:  EXTI4_Cb  = handler; EXTI4_CbArg  = object; break;
    case 5:  EXTI5_Cb  = handler; EXTI5_CbArg  = object; break;
    case 6:  EXTI6_Cb  = handler; EXTI6_CbArg  = object; break;
    case 7:  EXTI7_Cb  = handler; EXTI7_CbArg  = object; break;
    case 8:  EXTI8_Cb  = handler; EXTI8_CbArg  = object; break;
    case 9:  EXTI9_Cb  = handler; EXTI9_CbArg  = object; break;
    case 10: EXTI10_Cb = handler; EXTI10_CbArg = object; break;
    case 11: EXTI11_Cb = handler; EXTI11_CbArg = object; break;
    case 12: EXTI12_Cb = handler; EXTI12_CbArg = object; break;
    case 13: EXTI13_Cb = handler; EXTI13_CbArg = object; break;
    case 14: EXTI14_Cb = handler; EXTI14_CbArg = object; break;
    case 15: EXTI15_Cb = handler; EXTI15_CbArg = object; break;
    default: break;
  }
}

void IRQ_EnableEXTI(uint8_t line, IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  IRQn_Type irq = irq_get_exti(line);
  if(irq == IRQ_Invalid) return;
  irq_set_exti(line, handler, object);
  NVIC_SetPriority(irq, encode_priority(priority));
  NVIC_EnableIRQ(irq);
}

void IRQ_DisableEXTI(uint8_t line)
{
  IRQn_Type irq = irq_get_exti(line);
  if(irq == IRQ_Invalid) return;
  NVIC_DisableIRQ(irq);
}

void IRQ_ClearPendingEXTI(uint8_t line)
{
  IRQn_Type irq = irq_get_exti(line);
  if(irq == IRQ_Invalid) return;
  NVIC_ClearPendingIRQ(irq);
}

//-------------------------------------------------------------------------------------------------
