// hal/host/sys/irq.c

#include "irq.h"

#include "xdef.h"

// No interrupt controller off-target. Every entry point is accepted and does nothing:
// a handler runs where the model calls it, not where a vector fires

//------------------------------------------------------------------------------------------ Enable

void IRQ_EnableTIM(TIM_TypeDef *tim, IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  unused(tim); unused(priority); unused(handler); unused(object);
}

void IRQ_EnableTIMCC(TIM_TypeDef *tim, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object)
{
  unused(tim); unused(priority); unused(handler); unused(object);
}

void IRQ_EnableUART(USART_TypeDef *uart, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object)
{
  unused(uart); unused(priority); unused(handler); unused(object);
}

void IRQ_EnableI2C(I2C_TypeDef *i2c, IRQ_Priority_t priority, IRQ_Handler_t event,
  IRQ_Handler_t error, void *object)
{
  unused(i2c); unused(priority); unused(event); unused(error); unused(object);
}

void IRQ_EnableSPI(SPI_TypeDef *spi, IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  unused(spi); unused(priority); unused(handler); unused(object);
}

void IRQ_EnableADC(IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  unused(priority); unused(handler); unused(object);
}

void IRQ_EnableDMA(DMA_CHx_t channel, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object)
{
  unused(channel); unused(priority); unused(handler); unused(object);
}

void IRQ_EnableEXTI(uint8_t line, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object)
{
  unused(line); unused(priority); unused(handler); unused(object);
}

void IRQ_EnableUSB(IRQ_Priority_t priority, IRQ_Handler_t handler, void *object)
{
  unused(priority); unused(handler); unused(object);
}

//----------------------------------------------------------------------------------------- Disable

void IRQ_DisableTIM(TIM_TypeDef *tim) { unused(tim); }
void IRQ_DisableUART(USART_TypeDef *uart) { unused(uart); }
void IRQ_DisableI2C(I2C_TypeDef *i2c) { unused(i2c); }
void IRQ_DisableSPI(SPI_TypeDef *spi) { unused(spi); }
void IRQ_DisableADC(void) {}
void IRQ_DisableDMA(DMA_CHx_t channel) { unused(channel); }
void IRQ_DisableEXTI(uint8_t line) { unused(line); }
void IRQ_DisableUSB(void) {}

//----------------------------------------------------------------------------------- Clear pending

void IRQ_ClearPendingTIM(TIM_TypeDef *tim) { unused(tim); }
void IRQ_ClearPendingUART(USART_TypeDef *uart) { unused(uart); }
void IRQ_ClearPendingI2C(I2C_TypeDef *i2c) { unused(i2c); }
void IRQ_ClearPendingSPI(SPI_TypeDef *spi) { unused(spi); }
void IRQ_ClearPendingADC(void) {}
void IRQ_ClearPendingDMA(DMA_CHx_t channel) { unused(channel); }
void IRQ_ClearPendingEXTI(uint8_t line) { unused(line); }
void IRQ_ClearPendingUSB(void) {}

//-------------------------------------------------------------------------------------------------
