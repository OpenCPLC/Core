// .tests/g474/test_vrts.c

/**
 * VRTS on Cortex-M4F: registers of the FPU kept across thread switches and interrupts.
 * `s16-s31` belong to a thread across `let`, which PendSV stacks for a thread that used the FPU;
 * `s0-s15` belong to a thread across an interrupt, which the core stacks lazily on entry.
 * Both are loaded and checked in assembly, so no compiler copy can hide a lost value.
 * A wait with no thread ready ends on the interrupt that meets it, not on a later one.
 */
#include <test.h>
#include <vrts.h>
#include <tim.h>

#include "tests.h"

//---------------------------------------------------------------------------------------- Internal

volatile uint32_t TestsFpuMisses;
static bool noise; // the other thread runs, or waits and leaves the core to the idle

static bool noise_on(void *subject)
{
  unused(subject);
  return noise;
}

void tests_fpu_noise(void)
{
  while(1) if(!timeout(1000, noise_on, NULL)) TestsFpuMisses += fpu_hold(0x40000000u, 100);
}

// Float work in an interrupt: its own values in `s0-s15` while a thread holds others there
static volatile float interrupt_sum;
static volatile uint32_t interrupt_count;

static void interrupt_float(void *arg)
{
  unused(arg);
  float sum = 0.0f;
  for(uint8_t i = 1; i <= 16; i++) sum += 1.0f / (float)i;
  interrupt_sum = sum;
  interrupt_count++;
}

// Update interrupt of TIM6 at 20kHz: 170MHz over 8500
static TIM_t ticker = {
  .reg = TIM6,
  .irq_priority = IRQ_Priority_High,
  .prescaler = 1,
  .auto_reload = 8499,
  .Callback = interrupt_float,
  .enable_interrupt = true,
};

// An interrupt came since `interrupt_count` read `*subject`
static bool interrupt_came(void *subject)
{
  return interrupt_count != *(uint32_t *)subject;
}

//------------------------------------------------------------------------------------------- Cases

static void upper_fpu_registers_survive_switches(void)
{
  uint32_t before = TestsFpuMisses;
  noise = true;
  uint32_t misses = fpu_hold(0x3F800000u, 5000);
  noise = false;
  TEST_Equal(misses, 0u, "s16-s31 after 5000 switches");
  TEST_Equal(TestsFpuMisses, before, "s16-s31 of the other thread");
}

static void lower_fpu_registers_survive_interrupts(void)
{
  TIM_Enable(&ticker);
  uint32_t count = interrupt_count;
  uint32_t misses = fpu_spin(0x3F000000u, 20000000);
  TIM_Disable(&ticker);
  uint32_t interrupts = interrupt_count - count;
  TEST_Check(interrupts > 1000, "interrupts during the spin %u", interrupts);
  TEST_Equal(misses, 0u, "s0-s15 across interrupts using the FPU");
  TEST_Near(interrupt_sum, 3.3807f, 0.001, "sum of the interrupt");
}

// Work before the wait grows by a step a round, so interrupts come at every place of the idle
static void wait_ends_on_its_interrupt(void)
{
  TIM_Enable(&ticker);
  uint32_t late = 0;
  for(uint32_t i = 0; i < 20000; i++) {
    uint32_t count = interrupt_count;
    for(volatile uint32_t work = i % 400; work; work--);
    (void)timeout(10, interrupt_came, &count);
    if(interrupt_count - count > 1) late++;
  }
  TIM_Disable(&ticker);
  TEST_Equal(late, 0u, "waits over an interrupt late of 20000");
}

void cases_vrts(void)
{
  TIM_Init(&ticker);
  TEST(upper_fpu_registers_survive_switches);
  TEST(lower_fpu_registers_survive_interrupts);
  TEST(wait_ends_on_its_interrupt);
}
