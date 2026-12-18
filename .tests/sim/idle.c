// .tests/sim/idle.c

// Firmware of `idle.py`: a thread waits for a button, the others for the end of a `delay`.
// The script sets `IDLE_STOP` and `IDLE_LOOP`, and watches the functions without `static` by name.

#include <irq.h>
#include <pwr.h>
#include <vrts.h>

static const uint8_t period_ms[] = { 2, 3, 5, 7, 11, 13, 17 }; // of each thread on `delay`
static uint32_t stacks[1 + sizeof(period_ms)][128] __attribute__((aligned(8)));
static volatile bool pressed;

__attribute__((noinline)) void button_irq(void *arg)
{
  unused(arg);
  pressed = true;
}

__attribute__((noinline)) void button_answer(void)
{
  pressed = false;
}

__attribute__((noinline)) void delay_over(bool wrong)
{
  unused(wrong);
  __NOP();
}

void HardFault_Handler(void)
{
  while(1);
}

bool vrts_idle_stop(void)
{
  return IDLE_STOP;
}

static bool button_down(void *subject)
{
  unused(subject);
  return pressed;
}

static void thread_button(void)
{
  while(1) if(!timeout(1000, button_down, NULL)) button_answer();
}

static void thread_delay(void)
{
  uint32_t ms = period_ms[vrts_active_thread() - 1];
  while(1) {
    uint64_t end = tick_keep(ms);
    delay(ms);
    delay_over(tick_now() != end);
  }
}

// A program without threads, its delay the longest sleep of `PWR_Idle`
static void loop(void)
{
  while(1) {
    uint32_t slept_us = 0;
    __disable_irq();
    if(!pressed) slept_us = PWR_Idle(5, IDLE_STOP);
    __enable_irq();
    __ISB(); // an interrupt pending by now runs before the next check
    if(pressed) button_answer();
    else delay_over(slept_us > 5100); // a count of LSE is 30.5µs
  }
}

int main(void)
{
  RCC_64MHz();
  IRQ_EnableEXTI(0, IRQ_Priority_Low, button_irq, NULL);
  EXTI->IMR1 |= EXTI_IMR1_IM0;
  if(IDLE_LOOP) loop();
  systick_init(1);
  vrts_thread(thread_button, stacks[0], 128);
  for(uint32_t i = 1; i <= sizeof(period_ms); i++) vrts_thread(thread_delay, stacks[i], 128);
  vrts_init();
}
