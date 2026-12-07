// .tests/test_modbus_master.c

// Modbus RTU master against a slave on the line: each request goes out as the protocol
// lays it, the first address ahead of the quantity, and the answer comes back to the caller.

#include <string.h>

#include "test.h"
#include "plc/com/modbus_master.c"

#define SLAVE 0x11

static uint8_t rx_memory[300];
static BUFF_t rx = { .memory = rx_memory, .size = sizeof(rx_memory) };
static UART_t port = { .UART_19200, .buff = &rx };

static uint8_t request[256];
static uint16_t request_len;
static uint8_t answer[64];
static uint8_t answer_len;

// Slave on the line: keeps the request and sends `answer` back with its CRC
static void slave_line(void *ctx, const uint8_t *data, uint16_t len)
{
  unused(ctx);
  request_len = len;
  memcpy(request, data, len);
  uint8_t bytes[66];
  memcpy(bytes, answer, answer_len);
  uint16_t size = CRC_Append(&crc16_modbus, bytes, answer_len);
  for(uint16_t i = 0; i < size; i++) BUFF_Push(&rx, bytes[i]);
  BUFF_Break(&rx);
}

static void answers(const uint8_t *frame, uint8_t len)
{
  memcpy(answer, frame, len);
  answer_len = len;
  request_len = 0;
}

// The master put `frame` with its CRC on the line
static void requested(const uint8_t *frame, uint8_t len, const char *msg)
{
  uint8_t expected[260];
  memcpy(expected, frame, len);
  len = (uint8_t)CRC_Append(&crc16_modbus, expected, len);
  TEST_Check(request_len == len, "%s, length", msg);
  TEST_Bytes(request, expected, len, msg);
}

//-------------------------------------------------------------------------------------------- Bits

static void reads_coils_from_a_start(void)
{
  static const uint8_t reply[] = { SLAVE, 0x01, 0x01, 0x05 };
  answers(reply, sizeof(reply));
  bool coils[3] = { false, true, false };
  TEST_Check(MODBUS_ReadBits(&port, SLAVE, 0x0102, 3, coils, 100) == MODBUS_Ok);
  static const uint8_t frame[] = { SLAVE, 0x01, 0x01, 0x02, 0x00, 0x03 };
  requested(frame, sizeof(frame), "three coils from 0x0102");
  TEST_Check(coils[0] && !coils[1] && coils[2], "coils as the slave sent them");
}

static void writes_coils_from_a_start(void)
{
  static const uint8_t reply[] = { SLAVE, 0x0F, 0x01, 0x02, 0x00, 0x03 };
  answers(reply, sizeof(reply));
  bool coils[3] = { true, false, true };
  TEST_Check(MODBUS_WriteBits(&port, SLAVE, 0x0102, 3, coils, 100) == MODBUS_Ok);
  static const uint8_t frame[] = { SLAVE, 0x0F, 0x01, 0x02, 0x00, 0x03, 0x01, 0x05 };
  requested(frame, sizeof(frame), "three coils to 0x0102");
}

//--------------------------------------------------------------------------------------- Registers

static void reads_registers_from_a_start(void)
{
  static const uint8_t reply[] = { SLAVE, 0x03, 0x04, 0x12, 0x34, 0x56, 0x78 };
  answers(reply, sizeof(reply));
  uint16_t values[2] = { 0, 0 };
  TEST_Check(MODBUS_ReadHoldingRegisters(&port, SLAVE, 0x0102, 2, values, 100) == MODBUS_Ok);
  static const uint8_t frame[] = { SLAVE, 0x03, 0x01, 0x02, 0x00, 0x02 };
  requested(frame, sizeof(frame), "two registers from 0x0102");
  TEST_Check(values[0] == 0x1234 && values[1] == 0x5678, "values as the slave sent them");
}

static void writes_registers_from_a_start(void)
{
  static const uint8_t reply[] = { SLAVE, 0x10, 0x01, 0x02, 0x00, 0x02 };
  answers(reply, sizeof(reply));
  uint16_t values[2] = { 0x1234, 0x5678 };
  TEST_Check(MODBUS_WriteRegisters(&port, SLAVE, 0x0102, 2, values, 100) == MODBUS_Ok);
  static const uint8_t frame[] = {
    SLAVE, 0x10, 0x01, 0x02, 0x00, 0x02, 0x04, 0x12, 0x34, 0x56, 0x78,
  };
  requested(frame, sizeof(frame), "two registers to 0x0102");
}

//-------------------------------------------------------------------------------------------------

void TEST_Cases(void)
{
  UART_Init(&port);
  UART_HostAttach(&port, &slave_line, NULL);
  TEST(reads_coils_from_a_start);
  TEST(writes_coils_from_a_start);
  TEST(reads_registers_from_a_start);
  TEST(writes_registers_from_a_start);
}
