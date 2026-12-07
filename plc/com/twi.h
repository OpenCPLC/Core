// plc/com/twi.h

#ifndef TWI_H_
#define TWI_H_

#include "i2c_master.h"
#include "vrts.h"

void TWI_Init(I2C_Master_t *i2c);
bool TWI_IsBusy(void);
bool TWI_IsFree(void);

// Blocking transfers on the bus of `TWI_Init`, `ERR` on a refused start, a timeout or a NACK
status_t TWI_Read(uint8_t addr, uint8_t *data, uint16_t len);
status_t TWI_Write(uint8_t addr, uint8_t *data, uint16_t len);
status_t TWI_ReadReg(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t len);
status_t TWI_WriteReg(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t len);

#endif
