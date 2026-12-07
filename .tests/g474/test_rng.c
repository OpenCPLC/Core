// .tests/g474/test_rng.c

/**
 * RNG on `HSI48`: words come with no clock or seed error, and no two in a row repeat.
 */
#include <rng.h>
#include <test.h>

#include "tests.h"

static void words_differ(void)
{
  RNG_Init(RNG_Source_Void, RNG_Divider_1);
  uint32_t words[8];
  for(uint8_t i = 0; i < array_len(words); i++) words[i] = RNG_Run();
  uint32_t repeats = 0;
  for(uint8_t i = 1; i < array_len(words); i++) repeats += words[i] == words[i - 1];
  TEST_Equal(repeats, 0u, "words in a row repeat");
  TEST_Check(!(RNG->SR & (RNG_SR_CECS | RNG_SR_SECS)), "no clock or seed error");
}

void cases_rng(void)
{
  TEST(words_differ);
}
