// hal/stm32/per/cap.h

#ifndef CAP_H_
#define CAP_H_

#include "gpio.h"
#include "tim.h"

//------------------------------------------------------------------------------------------- Types

// Edge of the input that latches the counter
typedef enum {
  CAP_Edge_Rising = 0,
  CAP_Edge_Falling = 1,
  CAP_Edge_Both = 2,
} CAP_Edge_t;

//--------------------------------------------------------------------------------------- Structure

/**
 * @brief Edge captures of one general-purpose timer, up to four channels:
 *   an edge the digital filter lets through latches the counter
 *   and calls `Callback` from the interrupt.
 *   The filter drops pulses shorter than its window, which an EXTI line cannot.
 *   The timer counts at the undivided clock, which the filters sample.
 * @param[in] reg Timer peripheral, `TIM2`, `TIM3`, ...; not an advanced timer,
 *   whose captures come on a vector of their own
 * @param[in] channel Pin of each capture, `CH1..4` at `0..3`, taken without a pull;
 *   a zero entry leaves that channel unused
 * @param[in] edge Edge captured, same indexing as `channel`
 * @param[in] filter Digital filter of the input, same indexing as `channel`
 * @param[in] irq_priority Interrupt priority
 * @param[in] Callback Called on every captured edge with its channel, from the interrupt
 * @param[in] callback_arg Argument of `Callback`
 * Internal:
 * @param _time Counter at the last edge of each channel [timer clocks]
 * @param _overcaptures Edges of each channel caught over an unread one
 */
typedef struct {
  TIM_TypeDef *reg;
  TIM_CHx_t channel[4];
  CAP_Edge_t edge[4];
  TIM_Filter_t filter[4];
  IRQ_Priority_t irq_priority;
  void (*Callback)(void *, TIM_Channel_t);
  void *callback_arg;
  // internal
  volatile uint32_t _time[4];
  volatile uint32_t _overcaptures[4];
} CAP_t;

//--------------------------------------------------------------------------------------------- API

/**
 * @brief Clock the timer, give the pins to their channels and start capturing.
 * @param[in,out] cap Capture instance
 */
void CAP_Init(CAP_t *cap);

/**
 * @brief Level of the pin of a channel, read ahead of the filter.
 * @param[in] cap Capture instance
 * @param[in] channel Channel with a pin, `TIM_CH1..4`
 * @return `true` when high
 */
bool CAP_Level(const CAP_t *cap, TIM_Channel_t channel);

//------------------------------------------------------------------------------------------ Inline

/**
 * @brief Counter at the last captured edge of a channel,
 *   the one that called `Callback` when read from it.
 * @param[in] cap Capture instance
 * @param[in] channel Channel, `TIM_CH1..4`
 * @return Counter value [timer clocks]
 */
static inline uint32_t CAP_Time(const CAP_t *cap, TIM_Channel_t channel)
{
  return cap->_time[channel];
}

/**
 * @brief Counter now, on the scale of `CAP_Time`.
 * @param[in] cap Capture instance
 * @return Counter value [timer clocks]
 */
static inline uint32_t CAP_Now(const CAP_t *cap) { return cap->reg->CNT; }

/**
 * @brief Edges of a channel caught while its previous one was still unread,
 *   each without a time of its own.
 * @param[in] cap Capture instance
 * @param[in] channel Channel, `TIM_CH1..4`
 * @return Edges lost since `CAP_Init`
 */
static inline uint32_t CAP_Overcaptures(const CAP_t *cap, TIM_Channel_t channel)
{
  return cap->_overcaptures[channel];
}

//-------------------------------------------------------------------------------------------------
#endif
