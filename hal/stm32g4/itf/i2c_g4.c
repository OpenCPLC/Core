// hal/stm32g4/itf/i2c_g4.c

#include "i2c.h"

//-------------------------------------------------------------------------------------------------

const GPIO_Map_t I2C_SCL_MAP[] = {
  [I2C1_SCL_PA13] = { .port = GPIOA, .pin = 13, .alternate = 4 },
  [I2C1_SCL_PA15] = { .port = GPIOA, .pin = 15, .alternate = 4 },
  [I2C1_SCL_PB8]  = { .port = GPIOB, .pin = 8,  .alternate = 4 },
  [I2C2_SCL_PA9]  = { .port = GPIOA, .pin = 9,  .alternate = 4 },
  [I2C2_SCL_PC4]  = { .port = GPIOC, .pin = 4,  .alternate = 4 },
  [I2C3_SCL_PA8]  = { .port = GPIOA, .pin = 8,  .alternate = 2 },
  [I2C3_SCL_PC8]  = { .port = GPIOC, .pin = 8,  .alternate = 8 },
  [I2C4_SCL_PA13] = { .port = GPIOA, .pin = 13, .alternate = 3 },
  [I2C4_SCL_PC6]  = { .port = GPIOC, .pin = 6,  .alternate = 8 },
};

const GPIO_Map_t I2C_SDA_MAP[] = {
  [I2C1_SDA_PA14] = { .port = GPIOA, .pin = 14, .alternate = 4 },
  [I2C1_SDA_PB7]  = { .port = GPIOB, .pin = 7,  .alternate = 4 },
  [I2C1_SDA_PB9]  = { .port = GPIOB, .pin = 9,  .alternate = 4 },
  [I2C2_SDA_PA8]  = { .port = GPIOA, .pin = 8,  .alternate = 4 },
  [I2C2_SDA_PF0]  = { .port = GPIOF, .pin = 0,  .alternate = 4 },
  [I2C3_SDA_PB5]  = { .port = GPIOB, .pin = 5,  .alternate = 8 },
  [I2C3_SDA_PC9]  = { .port = GPIOC, .pin = 9,  .alternate = 8 },
  [I2C3_SDA_PC11] = { .port = GPIOC, .pin = 11, .alternate = 8 },
  [I2C4_SDA_PB7]  = { .port = GPIOB, .pin = 7,  .alternate = 3 },
  [I2C4_SDA_PC7]  = { .port = GPIOC, .pin = 7,  .alternate = 8 },
};

//-------------------------------------------------------------------------------------------------

void I2C_Reset(I2C_TypeDef *reg)
{
  reg->CR1 &= ~I2C_CR1_PE;
  switch((uint32_t)reg) {
    case (uint32_t)I2C1:
      RCC->APB1RSTR1 |= RCC_APB1RSTR1_I2C1RST;
      RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_I2C1RST;
      break;
    case (uint32_t)I2C2:
      RCC->APB1RSTR1 |= RCC_APB1RSTR1_I2C2RST;
      RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_I2C2RST;
      break;
    case (uint32_t)I2C3:
      RCC->APB1RSTR1 |= RCC_APB1RSTR1_I2C3RST;
      RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_I2C3RST;
      break;
    case (uint32_t)I2C4:
      RCC->APB1RSTR2 |= RCC_APB1RSTR2_I2C4RST;
      RCC->APB1RSTR2 &= ~RCC_APB1RSTR2_I2C4RST;
      break;
    default: break;
  }
}

void I2C_DmaSetTxRequest(I2C_TypeDef *reg, DMA_t *dma)
{
  switch((uint32_t)reg) {
    case (uint32_t)I2C1: dma->mux->CCR |= DMAMUX_REQ_I2C1_TX; break;
    case (uint32_t)I2C2: dma->mux->CCR |= DMAMUX_REQ_I2C2_TX; break;
    case (uint32_t)I2C3: dma->mux->CCR |= DMAMUX_REQ_I2C3_TX; break;
    case (uint32_t)I2C4: dma->mux->CCR |= DMAMUX_REQ_I2C4_TX; break;
    default: break;
  }
}

void I2C_DmaSetRxRequest(I2C_TypeDef *reg, DMA_t *dma)
{
  switch((uint32_t)reg) {
    case (uint32_t)I2C1: dma->mux->CCR |= DMAMUX_REQ_I2C1_RX; break;
    case (uint32_t)I2C2: dma->mux->CCR |= DMAMUX_REQ_I2C2_RX; break;
    case (uint32_t)I2C3: dma->mux->CCR |= DMAMUX_REQ_I2C3_RX; break;
    case (uint32_t)I2C4: dma->mux->CCR |= DMAMUX_REQ_I2C4_RX; break;
    default: break;
  }
}

//-------------------------------------------------------------------------------------------------
