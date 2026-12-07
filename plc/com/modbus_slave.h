// plc/com/modbus_slave.h

#ifndef MODBUS_SLAVE_H_
#define MODBUS_SLAVE_H_

#include "uart.h"
#include "modbus.h"
#include "crc.h"

//-------------------------------------------------------------------------------------------------

typedef enum {
  MODBUS_Status_None = 0,         // no new frame received
  MODBUS_Status_Handled = 1,      // valid frame received and processed (address matched)
  MODBUS_Status_Ignored = 2,      // valid frame received but addressed to another device
  MODBUS_Status_UartBusy = 3,     // UART is currently busy (TX or RX in progress)
  MODBUS_Status_TooShort = 4,     // frame is too short to be valid
  MODBUS_Status_InvalidSize = 5,  // data length does not match function specification
  MODBUS_Status_InvalidCRC = 6,   // CRC check failed
  MODBUS_Status_SendError = 7,    // failed to send response frame
} MODBUS_Status_t;

#define MODBUS_IsError(status) ((status) >= MODBUS_Status_TooShort)

/**
 * @brief Modbus RTU slave over a register map.
 * @param[in] uart Port of the bus
 * @param[in] address Slave address
 * @param[in] reg_read Registers a master reads
 * @param[out] reg_write Registers a master writes, `reg_read` itself where one map serves both
 * @param[in] reg_count Registers in a map
 * @param[in] write_mask Per-register write permission, `true` = writable, `NULL` = all
 * @param[out] update_flag Per-register flag set when a master changed the value
 * Internal:
 * @param _update_any A master changed a register since `MODBUS_HasUpdate`
 * @param _tx Answer on its way out, a block of the heap
 * @param _rx Request being served, a block of the heap
 */
typedef struct {
  UART_t *uart;
  uint8_t address;
  uint16_t *reg_read;
  uint16_t *reg_write;
  uint16_t reg_count;
  const bool *write_mask;
  bool *update_flag;
  // internal
  bool _update_any;
  uint8_t *_tx;
  uint8_t *_rx;
} MODBUS_Slave_t;

MODBUS_Status_t MODBUS_Loop(MODBUS_Slave_t *modbus);

/**
 * @brief Check if the master updated any register and clear the flag.
 *   Per-register flags in `update_flag` are left set, the caller clears them.
 * @param[in,out] modbus Slave instance
 * @return `true` when an update arrived since the previous call
 */
bool MODBUS_HasUpdate(MODBUS_Slave_t *modbus);

//-------------------------------------------------------------------------------------------------
#endif
