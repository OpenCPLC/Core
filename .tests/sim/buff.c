// .tests/sim/buff.c

// Firmware of `buff.py`: the main loop counts messages of a buffer the button closes one by one.
// The script watches the functions without `static` by name.

#include <irq.h>
#include <pwr.h>
#include <buff.h>

static uint8_t memory[64];
static BUFF_t buff = { .memory = memory, .size = sizeof(memory) };

__attribute__((noinline)) void button_irq(void *arg)
{
  unused(arg);
  BUFF_Append(&buff, 0x55);
  BUFF_Break(&buff);
}

__attribute__((noinline)) void count_seen(uint16_t count)
{
  unused(count);
  __NOP();
}

void HardFault_Handler(void)
{
  while(1);
}

int main(void)
{
  RCC_64MHz();
  BUFF_Init(&buff);
  IRQ_EnableEXTI(0, IRQ_Priority_Low, button_irq, NULL);
  EXTI->IMR1 |= EXTI_IMR1_IM0;
  while(1) {
    uint16_t count = BUFF_MessageCount(&buff);
    count_seen(count);
    if(count > 1) BUFF_Skip(&buff); // one message kept, so the index goes round the ring
  }
}
