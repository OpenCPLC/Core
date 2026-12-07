// hal/stm32/sys/irq.h

#ifndef IRQ_H_
#define IRQ_H_

#include <stdint.h>
#include <stdbool.h>
#include "dma.h"

//---------------------------------------------------------------------------------- Family include

#if defined(STM32G0)
  #include "irq_g0.h"
#elif defined(STM32WB)
  #include "irq_wb.h"
#elif defined(STM32G4)
  #include "irq_g4.h"
#endif

//------------------------------------------------------------------------------------------- Types

// Handler called from the vector with the object registered next to it
typedef void (*IRQ_Handler_t)(void *);

//------------------------------------------------------------------------------------------ Enable

// Route a peripheral interrupt to `handler(object)` at `priority`; the I2C error vector
// takes its own handler where the family has one.

void IRQ_EnableTIM(TIM_TypeDef *tim, IRQ_Priority_t priority, IRQ_Handler_t handler, void *object);
void IRQ_EnableTIMCC(TIM_TypeDef *tim, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object);
void IRQ_EnableUART(USART_TypeDef *uart, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object);
void IRQ_EnableI2C(I2C_TypeDef *i2c, IRQ_Priority_t priority, IRQ_Handler_t event,
  IRQ_Handler_t error, void *object);
void IRQ_EnableSPI(SPI_TypeDef *spi, IRQ_Priority_t priority, IRQ_Handler_t handler, void *object);
void IRQ_EnableADC(IRQ_Priority_t priority, IRQ_Handler_t handler, void *object);
void IRQ_EnableDMA(DMA_CHx_t channel, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object);
void IRQ_EnableEXTI(uint8_t line, IRQ_Priority_t priority, IRQ_Handler_t handler,
  void *object);
void IRQ_EnableUSB(IRQ_Priority_t priority, IRQ_Handler_t handler, void *object);
void IRQ_EnableIPCC(IRQ_Priority_t priority, IRQ_Handler_t rx, IRQ_Handler_t tx,
  void *object);

//----------------------------------------------------------------------------------------- Disable

void IRQ_DisableTIM(TIM_TypeDef *tim);
void IRQ_DisableUART(USART_TypeDef *uart);
void IRQ_DisableI2C(I2C_TypeDef *i2c);
void IRQ_DisableSPI(SPI_TypeDef *spi);
void IRQ_DisableADC(void);
void IRQ_DisableDMA(DMA_CHx_t channel);
void IRQ_DisableEXTI(uint8_t line);
void IRQ_DisableUSB(void);
void IRQ_DisableIPCC(void);

//----------------------------------------------------------------------------------- Clear pending

// Drop an edge latched while the interrupt was masked

void IRQ_ClearPendingTIM(TIM_TypeDef *tim);
void IRQ_ClearPendingUART(USART_TypeDef *uart);
void IRQ_ClearPendingI2C(I2C_TypeDef *i2c);
void IRQ_ClearPendingSPI(SPI_TypeDef *spi);
void IRQ_ClearPendingADC(void);
void IRQ_ClearPendingDMA(DMA_CHx_t channel);
void IRQ_ClearPendingEXTI(uint8_t line);
void IRQ_ClearPendingUSB(void);
void IRQ_ClearPendingIPCC(void);

//-------------------------------------------------------------------------------------------------
#endif
