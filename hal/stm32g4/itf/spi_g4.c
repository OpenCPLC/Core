// hal/stm32g4/itf/spi_g4.c

#include "spi.h"

//-------------------------------------------------------------------------------------------------

const GPIO_Map_t SPI_SCK_MAP[] = {
  [SPI1_SCK_PA5]  = { .port = GPIOA, .pin = 5,  .alternate = 5 },
  [SPI1_SCK_PB3]  = { .port = GPIOB, .pin = 3,  .alternate = 5 },
  [SPI2_SCK_PB13] = { .port = GPIOB, .pin = 13, .alternate = 5 },
  [SPI2_SCK_PF1]  = { .port = GPIOF, .pin = 1,  .alternate = 5 },
  [SPI3_SCK_PB3]  = { .port = GPIOB, .pin = 3,  .alternate = 6 },
  [SPI3_SCK_PC10] = { .port = GPIOC, .pin = 10, .alternate = 6 },
};

const GPIO_Map_t SPI_MISO_MAP[] = {
  [SPI1_MISO_PA6]  = { .port = GPIOA, .pin = 6,  .alternate = 5 },
  [SPI1_MISO_PB4]  = { .port = GPIOB, .pin = 4,  .alternate = 5 },
  [SPI2_MISO_PA10] = { .port = GPIOA, .pin = 10, .alternate = 5 },
  [SPI2_MISO_PB14] = { .port = GPIOB, .pin = 14, .alternate = 5 },
  [SPI3_MISO_PB4]  = { .port = GPIOB, .pin = 4,  .alternate = 6 },
  [SPI3_MISO_PC11] = { .port = GPIOC, .pin = 11, .alternate = 6 },
};

const GPIO_Map_t SPI_MOSI_MAP[] = {
  [SPI1_MOSI_PA7]  = { .port = GPIOA, .pin = 7,  .alternate = 5 },
  [SPI1_MOSI_PB5]  = { .port = GPIOB, .pin = 5,  .alternate = 5 },
  [SPI2_MOSI_PA11] = { .port = GPIOA, .pin = 11, .alternate = 5 },
  [SPI2_MOSI_PB15] = { .port = GPIOB, .pin = 15, .alternate = 5 },
  [SPI3_MOSI_PB5]  = { .port = GPIOB, .pin = 5,  .alternate = 6 },
  [SPI3_MOSI_PC12] = { .port = GPIOC, .pin = 12, .alternate = 6 },
};

//-------------------------------------------------------------------------------------------------

void SPI_DmaSetRxRequest(SPI_TypeDef *reg, DMA_t *dma)
{
  switch((uint32_t)reg) {
    case (uint32_t)SPI1: dma->mux->CCR |= DMAMUX_REQ_SPI1_RX; break;
    case (uint32_t)SPI2: dma->mux->CCR |= DMAMUX_REQ_SPI2_RX; break;
    case (uint32_t)SPI3: dma->mux->CCR |= DMAMUX_REQ_SPI3_RX; break;
    default: break;
  }
}

void SPI_DmaSetTxRequest(SPI_TypeDef *reg, DMA_t *dma)
{
  switch((uint32_t)reg) {
    case (uint32_t)SPI1: dma->mux->CCR |= DMAMUX_REQ_SPI1_TX; break;
    case (uint32_t)SPI2: dma->mux->CCR |= DMAMUX_REQ_SPI2_TX; break;
    case (uint32_t)SPI3: dma->mux->CCR |= DMAMUX_REQ_SPI3_TX; break;
    default: break;
  }
}

//-------------------------------------------------------------------------------------------------
