// .tests/sim/buff.c

// Firmware of `buff.py`: a thread counts, reads and clears a buffer the button brings bytes into.
// The script watches the functions without `static` by name.

#include <irq.h>
#include <pwr.h>
#include <buff.h>

// `read_trial` fills it together with the queue of messages
static uint8_t memory[BUFF_MSG_LIMIT + 1];
static BUFF_t buff = { .memory = memory, .size = sizeof(memory) };

// Message of `size` bytes counted up from `first`
static void put(uint8_t first, uint8_t size)
{
  while(size--) BUFF_Append(&buff, first++);
  BUFF_Break(&buff);
}

// `true` when the next message is what `put` made of the same arguments
static bool reads(uint8_t first, uint8_t size)
{
  uint8_t bytes[sizeof(memory)];
  if(BUFF_Read(&buff, bytes) != size) return false;
  for(uint8_t i = 0; i < size; i++) {
    if(bytes[i] != (uint8_t)(first + i)) return false;
  }
  return true;
}

// Two messages and a third still open, all at once as USB brings them
__attribute__((noinline)) void button_irq(void *arg)
{
  unused(arg);
  put(0x80, 1);
  put(0x81, 1);
  for(uint8_t i = 0; i < 8; i++) BUFF_Append(&buff, 0x90 + i);
}

//------------------------------------------------------------------------------------------ Trials

// The button is pressed from here
__attribute__((noinline)) void ready(void)
{
  __enable_irq();
}

// End of a trial, `good` when the thread got what it should
__attribute__((noinline)) void done(bool good)
{
  unused(good);
  __NOP();
}

// Interrupts off, the buffer empty with its indexes of bytes and messages at `place`
static void set_up(uint8_t place)
{
  __disable_irq();
  BUFF_Init(&buff);
  while(place--) {
    put(0, 1);
    BUFF_Skip(&buff);
  }
}

// Takes out what still waits, then a message as long as the ring has to fit:
// a byte left behind or counted twice shows.
static void finish(bool good)
{
  __disable_irq();
  BUFF_Break(&buff);
  while(BUFF_Skip(&buff));
  put(0, sizeof(memory) - 1);
  done(good && reads(0, sizeof(memory) - 1));
}

// One message waits and the next one takes the index of messages over its end
static void count_trial(void)
{
  set_up(BUFF_MSG_LIMIT - 2);
  put(0, 1);
  ready();
  uint16_t count = BUFF_MessageCount(&buff);
  finish(count == 1 || count == 3);
}

// Ring and queue full, both with their oldest entry at the end
static void read_trial(void)
{
  set_up(BUFF_MSG_LIMIT - 1);
  put(0, 2);
  for(uint8_t i = 2; i < BUFF_MSG_LIMIT; i++) put(i, 1);
  ready();
  bool good = reads(0, 2);
  for(uint8_t i = 2; i < BUFF_MSG_LIMIT; i++) good &= reads(i, 1);
  finish(good);
}

// One message waits and another is open. A clear leaves interrupts as it found them.
static void clear_trial(void)
{
  set_up(0);
  BUFF_Clear(&buff);
  bool masked = __get_PRIMASK();
  put(0, 2);
  BUFF_Append(&buff, 2);
  ready();
  BUFF_Clear(&buff);
  finish(masked && !__get_PRIMASK());
}

//-------------------------------------------------------------------------------------------- Main

void HardFault_Handler(void)
{
  while(1);
}

int main(void)
{
  RCC_64MHz();
  IRQ_EnableEXTI(0, IRQ_Priority_Low, button_irq, NULL);
  EXTI->IMR1 |= EXTI_IMR1_IM0;
  while(1) {
    count_trial();
    read_trial();
    clear_trial();
  }
}
