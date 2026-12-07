// .tests/g474/test_flash.c

/**
 * Flash of STM32G4 in two banks of 2kB pages: erase and double-word program of the last page
 * of each bank, a read straight after both, the record of `FLASH_Save` and the OTP through ECC.
 * The pages are the top of each bank, far past the image of this program.
 */
#include <test.h>
#include <flash.h>

#include "tests.h"

//---------------------------------------------------------------------------------------- Internal

// Erase, program and read back one page, a plain read included: no cache line may outlive it
static void page_cycle(uint16_t page)
{
  uint32_t addr = FLASH_GetAddress(page, 0);
  TEST_Equal(FLASH_EraseFull(page), OK, "erase");
  TEST_Equal(FLASH_Read(addr), 0xFFFFFFFFu, "plain read of the erased page");
  TEST_Equal(FLASH_Write(addr, 0x12345678u, 0x9ABCDEF0u), OK, "double word programmed");
  TEST_Equal(FLASH_Read(addr), 0x12345678u, "plain read of the program");
  uint32_t word[2];
  bool corrected;
  TEST_Equal(FLASH_Copy(addr, word, sizeof(word), &corrected), OK, "read through ECC");
  TEST_Equal(word[1], 0x9ABCDEF0u, "second word");
  TEST_Check(!corrected, "no ECC correction");
  TEST_Equal(FLASH_Write(addr, 1, 2), ERR, "programmed double word refuses another program");
  TEST_Equal(FLASH_Erase(page), OK, "erase again");
  TEST_Equal(FLASH_Read(addr), 0xFFFFFFFFu, "plain read after the erase");
}

//------------------------------------------------------------------------------------------- Cases

static void geometry_is_two_banks_of_2kB(void)
{
  TEST_Equal(FLASH_PAGE_SIZE, 2048u, "page size");
  TEST_Equal(FLASH_PAGES, 256u, "pages of 512kB");
}

static void last_page_of_bank_1_cycles(void) { page_cycle(127); }
static void first_page_of_bank_2_cycles(void) { page_cycle(128); }
static void last_page_of_bank_2_cycles(void) { page_cycle(255); }

static void record_saves_and_loads(void)
{
  uint8_t data[100];
  uint8_t back[100];
  for(uint8_t i = 0; i < sizeof(data); i++) data[i] = (uint8_t)(0xA5 ^ (i * 13));
  TEST_Equal(FLASH_Save(254, data, sizeof(data)), OK, "record saved");
  TEST_Check(FLASH_Compare(254, data, sizeof(data)), "record compares");
  TEST_Equal(FLASH_Load(254, back), sizeof(data), "record size");
  TEST_Bytes(back, data, sizeof(data), "record bytes");
}

static void otp_reads_through_ecc(void)
{
  bool corrected;
  status_t status = FLASH_Check(FLASH_OTP_BASE, FLASH_OTP_SIZE, &corrected);
  TEST_Equal(status, OK, "OTP read without ECC errors");
}

void cases_flash(void)
{
  TEST(geometry_is_two_banks_of_2kB);
  TEST(last_page_of_bank_1_cycles);
  TEST(first_page_of_bank_2_cycles);
  TEST(last_page_of_bank_2_cycles);
  TEST(record_saves_and_loads);
  TEST(otp_reads_through_ecc);
}
