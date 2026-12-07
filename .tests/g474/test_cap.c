// .tests/g474/test_cap.c

/**
 * Edge times of CAP on the 32-bit timers of STM32G4, through jumpers from one PWM source:
 * TIM3 drives PB4 at exactly 1ms, 170000 clocks, high for 85000 of them,
 * and its edges reach TIM2 CH1 on PA0, TIM2 CH3 on PB10 and TIM5 CH2 on PA1.
 * Source and captures count the same clock, so every gap comes out exact, to a clock.
 */
#include <test.h>
#include <vrts.h>
#include <cap.h>
#include <pwm.h>

#include "tests.h"

//---------------------------------------------------------------------------------------- Internal

#define CAP_TEST_EDGES 32

// 1kHz at 170MHz: 4 × 42500 clocks, high for half of them
static PWM_t source = {
  .reg = TIM3,
  .prescaler = 4,
  .auto_reload = 42499,
  .channel = { [TIM_CH1] = TIM3_CH1_PB4 },
  .align = PWM_Align_Edge,
};

// Captures of one timer with the edge times of each channel
typedef struct {
  CAP_t cap;
  uint32_t time[4][CAP_TEST_EDGES];
  volatile uint8_t count[4];
} Record_t;

static void record(void *arg, TIM_Channel_t channel)
{
  Record_t *rec = arg;
  uint8_t count = rec->count[channel];
  if(count >= CAP_TEST_EDGES) return;
  rec->time[channel][count] = CAP_Time(&rec->cap, channel);
  rec->count[channel] = count + 1;
}

// CH1 rising, CH3 both edges
static Record_t timer2 = {
  .cap = {
    .reg = TIM2,
    .channel[TIM_CH1] = TIM2_CH1_PA0,
    .channel[TIM_CH3] = TIM2_CH3_PB10,
    .edge[TIM_CH3] = CAP_Edge_Both,
    .irq_priority = IRQ_Priority_VeryHigh,
    .Callback = record,
    .callback_arg = &timer2,
  },
};

static Record_t timer5 = {
  .cap = {
    .reg = TIM5,
    .channel[TIM_CH2] = TIM5_CH2_PA1,
    .edge[TIM_CH2] = CAP_Edge_Falling,
    .irq_priority = IRQ_Priority_VeryHigh,
    .Callback = record,
    .callback_arg = &timer5,
  },
};

// Gaps between the recorded edges of a channel that differ from `gap` by more than a clock
static uint8_t gap_misses(const Record_t *rec, TIM_Channel_t channel, uint32_t gap)
{
  uint8_t misses = 0;
  for(uint8_t i = 1; i < rec->count[channel]; i++) {
    uint32_t span = rec->time[channel][i] - rec->time[channel][i - 1];
    if(span + 1 < gap || span > gap + 1) misses++;
  }
  return misses;
}

//------------------------------------------------------------------------------------------- Cases

static void edges_come_to_the_clock(void)
{
  PWM_Init(&source);
  PWM_SetValue(&source, TIM_CH1, 21250);
  CAP_Init(&timer2.cap);
  CAP_Init(&timer5.cap);
  delay(5);
  timer2.count[TIM_CH1] = timer2.count[TIM_CH3] = timer5.count[TIM_CH2] = 0;
  delay(60);
  TEST_Equal(timer2.count[TIM_CH1], CAP_TEST_EDGES, "rising edges, jumper PB4 to PA0");
  TEST_Equal(timer2.count[TIM_CH3], CAP_TEST_EDGES, "both edges, jumper PB4 to PB10");
  TEST_Equal(timer5.count[TIM_CH2], CAP_TEST_EDGES, "falling edges, jumper PB4 to PA1");
  TEST_Equal(gap_misses(&timer2, TIM_CH1, 170000), 0u, "1ms between rising edges of TIM2 CH1");
  TEST_Equal(gap_misses(&timer2, TIM_CH3, 85000), 0u, "0.5ms between edges of TIM2 CH3");
  TEST_Equal(gap_misses(&timer5, TIM_CH2, 170000), 0u, "1ms between falling edges of TIM5 CH2");
  TEST_Equal(CAP_Overcaptures(&timer2.cap, TIM_CH1), 0u, "no edge over an unread one");
  TEST_Check(CAP_Now(&timer2.cap) != CAP_Now(&timer2.cap), "counter of TIM2 runs");
}

void cases_cap(void)
{
  TEST(edges_come_to_the_clock);
}
