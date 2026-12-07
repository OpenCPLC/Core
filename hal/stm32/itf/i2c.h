// hal/stm32/itf/i2c.h

#ifndef I2C_H_
#define I2C_H_

#include "gpio.h"
#include "dma.h"
#include "sys.h"
#include "main.h"

//---------------------------------------------------------------------------------- Timing presets

// `TIMINGR` presets for the kernel clock, standard, fast and fast-plus mode.
// The kernel clock is the system clock, on STM32G4 HSI16 whatever the system clock.
#if defined(STM32G4)
  #define I2C_KERNEL_Hz 16000000
#else
  #define I2C_KERNEL_Hz SYS_CLOCK_FREQ
#endif

#if(I2C_KERNEL_Hz == 2000000)
  #define I2C_TIMING_100kHz  timing = 0x00000509, .filter = 0
#elif(I2C_KERNEL_Hz == 16000000)
  #define I2C_TIMING_100kHz  timing = 0x00503D5A, .filter = 0
  #define I2C_TIMING_400kHz  timing = 0x0010061A, .filter = 0
#elif(I2C_KERNEL_Hz == 32000000)
  #define I2C_TIMING_100kHz  timing = 0x00707CBB, .filter = 0
  #define I2C_TIMING_400kHz  timing = 0x00300F38, .filter = 0
  #define I2C_TIMING_1MHz    timing = 0x00100413, .filter = 0
#elif(I2C_KERNEL_Hz == 48000000)
  #define I2C_TIMING_100kHz  timing = 0x00C0D6FF, .filter = 0
  #define I2C_TIMING_400kHz  timing = 0x00501855, .filter = 0
  #define I2C_TIMING_1MHz    timing = 0x0020091C, .filter = 0
#elif(I2C_KERNEL_Hz == 64000000)
  #define I2C_TIMING_100kHz  timing = 0x10A13E56, .filter = 0
  #define I2C_TIMING_400kHz  timing = 0x00D00E28, .filter = 0
  #define I2C_TIMING_1MHz    timing = 0x00700818, .filter = 0
#elif(I2C_KERNEL_Hz == 18432000)
  #define I2C_TIMING_100kHz  timing = 0x10805E89, .filter = 0
  #define I2C_TIMING_400kHz  timing = 0x00900B22, .filter = 0
#elif(I2C_KERNEL_Hz == 59904000)
  #define I2C_TIMING_100kHz  timing = 0x109034E7, .filter = 0
  #define I2C_TIMING_400kHz  timing = 0x00400D14, .filter = 0
  #define I2C_TIMING_1MHz    timing = 0x0030060D, .filter = 0
#endif

//---------------------------------------------------------------------------------- Family include

#if defined(STM32G0)
  #include "i2c_g0.h"
#elif defined(STM32WB)
  #include "i2c_wb.h"
#elif defined(STM32G4)
  #include "i2c_g4.h"
#endif

//---------------------------------------------------------------------------------------- Pin maps

extern const GPIO_Map_t I2C_SCL_MAP[];
extern const GPIO_Map_t I2C_SDA_MAP[];

//---------------------------------------------------------------------------------------- Internal

// Family glue: peripheral reset and the DMAMUX request of each direction
void I2C_Reset(I2C_TypeDef *reg);
void I2C_DmaSetTxRequest(I2C_TypeDef *reg, DMA_t *dma);
void I2C_DmaSetRxRequest(I2C_TypeDef *reg, DMA_t *dma);

// Open drain whatever pulls the line up: a pin driven high would fight the other devices on it
void I2C_InitPin(const GPIO_Map_t *map, bool pull_up);

//-------------------------------------------------------------------------------------------------
#endif
