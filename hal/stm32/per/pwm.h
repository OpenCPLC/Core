// hal/stm32/per/pwm.h

#ifndef PWM_H_
#define PWM_H_

#include "gpio.h"
#include "tim.h"

//------------------------------------------------------------------------------------------- Types

// Counter alignment; values map directly to the `CMS` field.
// The center modes produce identical output waveforms
// and differ only in when compare interrupt flags fire:
// mode 1 on down-count, mode 2 on up-count, mode 3 in both directions.
// Mode 3 makes the compare interrupt cadence depend on the compare position
// (events near an extremum coalesce into one interrupt,
// mid-range ones fire twice per period),
// so time-critical users (`PWM_Trigger` interrupts) need mode 1, 2 or edge.
typedef enum {
  PWM_Align_Edge = 0,
  PWM_Align_Center1 = 1,
  PWM_Align_Center2 = 2,
  PWM_Align_Center3 = 3
} PWM_Align_t;

// Counter ticks in one period: `ARR + 1` edge-aligned (`0..ARR` inclusive),
// `2 * ARR` center-aligned (`0..ARR..0`, the turning points pass once).
#define pwm_period_ticks(arr, align) ((align) ? (2u * (arr)) : ((arr) + 1u))

// `ARR` register value for a target frequency, inverse of `pwm_period_ticks`
#define pwm_arr(freq_Hz, clock_Hz, align) \
  ((align) ? ((clock_Hz) / (freq_Hz) / 2u) : (((clock_Hz) / (freq_Hz)) - 1u))

//--------------------------------------------------------------------------------------- Structure

/**
 * @brief PWM outputs of one timer, up to four channels with their complements.
 * @param[in] reg Timer peripheral, `TIM1`, `TIM2`, ...
 * @param[in] prescaler Clock divider, `1` = undivided
 * @param[in] auto_reload Period, sets the frequency
 * @param[in] channel Pin of each output: `CH1..4` at `0..3`, `CH1N..4N` at `4..7`
 * @param[in] invert Output polarity, same indexing as `channel`
 * @param[in,out] value Compare value of `CH1..4`, kept current by the setters,
 *   which an interrupt may call
 * @param[in] align Counter alignment
 * @param[in] deadtime Dead time of the complementary pairs [ticks], `0..1008`
 * @param[in] dma_trig Raise a DMA request on update
 * @param[in] UpdateCallback Called on every update event, `NULL` = none
 * @param[in] update_arg Argument of `UpdateCallback`
 * @param[in] irq_priority Interrupt priority
 * Internal:
 * @param _ccer_mask Enable bits of the configured outputs, for timers without `BDTR`
 */
typedef struct {
  TIM_TypeDef *reg;
  uint32_t prescaler;
  uint32_t auto_reload;
  TIM_CHx_t channel[8];
  bool invert[8];
  volatile uint32_t value[4];
  PWM_Align_t align;
  uint16_t deadtime;
  bool dma_trig;
  void (*UpdateCallback)(void *);
  void *update_arg;
  IRQ_Priority_t irq_priority;
  // internal
  uint32_t _ccer_mask;
} PWM_t;

//--------------------------------------------------------------------------------------------- API

/**
 * @brief Clock the timer, configure the outputs and start it.
 * @param[in,out] pwm PWM instance
 */
void PWM_Init(PWM_t *pwm);

/**
 * @brief Set the clock divider.
 * @param[in,out] pwm PWM instance
 * @param[in] prescaler Divider, `1` = undivided
 */
void PWM_SetPrescaler(PWM_t *pwm, uint32_t prescaler);

/**
 * @brief Set the period.
 * @param[in,out] pwm PWM instance
 * @param[in] auto_reload Period, `0` is ignored
 */
void PWM_SetAutoreload(PWM_t *pwm, uint32_t auto_reload);

/**
 * @brief Set the compare value of a channel, a complement addresses its channel.
 * @param[in,out] pwm PWM instance
 * @param[in] channel Channel, `TIM_CH1..4` or `TIM_CH1N..4N`
 * @param[in] value Compare value
 */
void PWM_SetValue(PWM_t *pwm, TIM_Channel_t channel, uint32_t value);

/**
 * @brief Compare value of a channel.
 * @param[in] pwm PWM instance
 * @param[in] channel Channel
 * @return Compare value
 */
uint32_t PWM_GetValue(PWM_t *pwm, TIM_Channel_t channel);

/**
 * @brief Where the counter stands in its period, counted from the period's start:
 *   up to the crest and, in the center modes, on down to the bottom.
 * @param[in] pwm PWM instance
 * @return Position [ticks], `0` to `pwm_period_ticks` less one
 */
uint32_t PWM_GetPosition(const PWM_t *pwm);

/**
 * @brief Set the dead time of the complementary outputs. Values snap down to the nearest
 *   step the `DTG` encoding holds: 1 tick below 128, then 2, 8 and 16 ticks.
 * @param[in,out] pwm PWM instance
 * @param[in] deadtime Dead time [ticks], `0..1008`
 */
void PWM_SetDeadtime(PWM_t *pwm, uint16_t deadtime);

/**
 * @brief Output frequency from the prescaler and the period.
 * @param[in] pwm PWM instance
 * @return Frequency [Hz]
 */
float PWM_GetFrequency(const PWM_t *pwm);

/**
 * @brief Retune the timer to a target frequency:
 *   the smallest prescaler that fits the period in the 16-bit reload keeps duty resolution,
 *   and every active compare value is rescaled so the duty of each channel survives.
 *   One timer drives all its channels, so the change affects every output of this instance.
 * @param[in,out] pwm PWM instance
 * @param[in] frequency Target frequency [Hz]
 * @return Frequency applied [Hz]
 */
float PWM_SetFrequency(PWM_t *pwm, float frequency);

/**
 * @brief Change the counter alignment; briefly stops the counter, `CMS` demands it.
 * @param[in,out] pwm PWM instance
 * @param[in] align Counter alignment
 */
void PWM_SetAlign(PWM_t *pwm, PWM_Align_t align);

/**
 * @brief Enable or disable every output of the timer.
 * @param[in,out] pwm PWM instance
 * @param[in] enable Output state
 */
void PWM_OutputEnable(PWM_t *pwm, bool enable);

// Update interrupt on or off
void PWM_InterruptEnable(PWM_t *pwm);
void PWM_InterruptDisable(PWM_t *pwm);

/**
 * @brief Route a spare compare channel to `TRGO2` as a hardware trigger point
 *   (the ADC external trigger line).
 *   `OCxREF` in PWM mode 2 rises exactly once per period at the up-count compare;
 *   the reference lives independently of `CCxE` and `MOE`,
 *   so it runs with the outputs disabled.
 *   Advanced timers only (`TRGO2`); call after `PWM_Init`.
 * @param[in,out] pwm PWM instance
 * @param[in] channel Spare compare channel (`TIM_CH1..4`), not mapped to any pin
 * @param[in] compare Compare point in timer ticks;
 *   a center-aligned compare at `auto_reload` never fires, keep it below
 * @param[in] irq Also raise the capture/compare interrupt on the event,
 *   routed to a handler with `IRQ_EnableTIMCC`
 */
void PWM_Trigger(PWM_t *pwm, TIM_Channel_t channel, uint16_t compare, bool irq);

//------------------------------------------------------------------------------------------ Inline

/**
 * @brief Counter on from zero, the outputs following their values.
 * @param[in,out] pwm PWM instance
 */
static inline void PWM_Start(PWM_t *pwm)
{
  pwm->reg->CNT = 0;
  pwm->reg->CR1 |= TIM_CR1_CEN;
}

/**
 * @brief Counter stopped after an update event loads the values written,
 *   so an output set to `0` stops low.
 * @param[in,out] pwm PWM instance
 */
static inline void PWM_Stop(PWM_t *pwm)
{
  pwm->reg->EGR = TIM_EGR_UG;
  pwm->reg->CR1 &= ~TIM_CR1_CEN;
}

//-------------------------------------------------------------------------------------------------
#endif
