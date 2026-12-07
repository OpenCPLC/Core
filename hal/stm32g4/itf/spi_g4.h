// hal/stm32g4/itf/spi_g4.h

#ifndef SPI_G4_H_
#define SPI_G4_H_

//-------------------------------------------------------------------------------------------------

// Pins of STM32G474 in LQFP64
typedef enum {
  SPI_SCK_None = 0,
  SPI1_SCK_PA5, SPI1_SCK_PB3,
  SPI2_SCK_PB13, SPI2_SCK_PF1,
  SPI3_SCK_PB3, SPI3_SCK_PC10,
} SPI_SCK_t;

typedef enum {
  SPI_MISO_None = 0,
  SPI1_MISO_PA6, SPI1_MISO_PB4,
  SPI2_MISO_PA10, SPI2_MISO_PB14,
  SPI3_MISO_PB4, SPI3_MISO_PC11,
} SPI_MISO_t;

typedef enum {
  SPI_MOSI_None = 0,
  SPI1_MOSI_PA7, SPI1_MOSI_PB5,
  SPI2_MOSI_PA11, SPI2_MOSI_PB15,
  SPI3_MOSI_PB5, SPI3_MOSI_PC12,
} SPI_MOSI_t;

//-------------------------------------------------------------------------------------------------

#endif
