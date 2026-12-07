// .tests/g474/test_crc.c

/**
 * CRC unit of STM32G4 against the check values of the catalogue, the CRC of `"123456789"`.
 */
#include <test.h>
#include <crc.h>

#include "tests.h"

//------------------------------------------------------------------------------------------- Cases

static const char CHECK_INPUT[] = "123456789";

static void check_values_match_the_catalogue(void)
{
  TEST_Equal(CRC_Run(&crc32_iso, CHECK_INPUT, 9), 0xCBF43926u, "CRC-32/ISO-HDLC");
  TEST_Equal(CRC_Run(&crc16_modbus, CHECK_INPUT, 9), 0x4B37u, "CRC-16/MODBUS");
  TEST_Equal(CRC_Run(&crc8_maxim, CHECK_INPUT, 9), 0xA1u, "CRC-8/MAXIM-DOW");
}

static void appended_frame_checks_out(void)
{
  uint8_t frame[8] = { 0x01, 0x03, 0x00, 0x00, 0x00, 0x0C };
  uint16_t len = CRC_Append(&crc16_modbus, frame, 6);
  TEST_Equal(len, 8u, "Modbus frame with its CRC");
  TEST_Check(CRC_Ok(&crc16_modbus, frame, len), "frame with its CRC passes");
  frame[2] ^= 0x01;
  TEST_Check(!CRC_Ok(&crc16_modbus, frame, len), "frame with a flipped bit fails");
}

void cases_crc(void)
{
  TEST(check_values_match_the_catalogue);
  TEST(appended_frame_checks_out);
}
