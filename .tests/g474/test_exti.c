// .tests/g474/test_exti.c

/**
 * EXTI of STM32G4 through `SYSCFG`, through a jumper:
 * PB5 driven as an output, its edges counted on PB6, a line of the shared vector `EXTI9_5`.
 */
#include <test.h>
#include <vrts.h>
#include <gpio.h>

#include "tests.h"

//---------------------------------------------------------------------------------------- Internal

static GPIO_t drive = {
  .port = GPIOB,
  .pin = 5,
  .mode = GPIO_Mode_Output,
};

static EXTI_t line = {
  .port = GPIOB,
  .pin = 6,
  .mode = GPIO_Mode_Input,
  .pull = GPIO_Pull_Down,
  .rise_detect = true,
  .fall_detect = true,
  .irq_enable = true,
  .irq_priority = IRQ_Priority_Medium,
};

//------------------------------------------------------------------------------------------- Cases

static void edges_reach_the_line(void)
{
  GPIO_Init(&drive);
  GPIO_Rst(&drive);
  EXTI_Init(&line);
  delay(2);
  (void)EXTI_Events(&line);
  for(uint8_t i = 0; i < 50; i++) {
    GPIO_Set(&drive);
    delay(1);
    GPIO_Rst(&drive);
    delay(1);
  }
  TEST_Equal(EXTI_Rise(&line), 50u, "rising edges, jumper PB5 to PB6");
  TEST_Equal(EXTI_Fall(&line), 50u, "falling edges");
  EXTI_Off(&line);
  GPIO_Set(&drive);
  delay(2);
  TEST_Equal(EXTI_Events(&line), 0u, "no edge with the line off");
}

void cases_exti(void)
{
  TEST(edges_reach_the_line);
}
