// hal/stm32g4/itf/i2c_g4.h

#ifndef I2C_G4_H_
#define I2C_G4_H_

//-------------------------------------------------------------------------------------------------

// Pins of STM32G474 in LQFP64
typedef enum {
  I2C_SCL_None = 0,
  I2C1_SCL_PA13, I2C1_SCL_PA15, I2C1_SCL_PB8,
  I2C2_SCL_PA9, I2C2_SCL_PC4,
  I2C3_SCL_PA8, I2C3_SCL_PC8,
  I2C4_SCL_PA13, I2C4_SCL_PC6,
} I2C_SCL_t;

typedef enum {
  I2C_SDA_None = 0,
  I2C1_SDA_PA14, I2C1_SDA_PB7, I2C1_SDA_PB9,
  I2C2_SDA_PA8, I2C2_SDA_PF0,
  I2C3_SDA_PB5, I2C3_SDA_PC9, I2C3_SDA_PC11,
  I2C4_SDA_PB7, I2C4_SDA_PC7,
} I2C_SDA_t;

//-------------------------------------------------------------------------------------------------

#endif
