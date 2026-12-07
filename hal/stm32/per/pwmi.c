// hal/stm32/per/pwmi.c

#include "pwmi.h"

// Sentinel packed into `_count`: the round was just reconfigured and the next trigger
// still carries the previous channel's capture, so nothing may be accumulated yet
#define PWMI_CONFIG_NOT_READY 0xFFFF

//---------------------------------------------------------------------------------------- Internal

static void run(PWMI_t *pwmi);

// Every step of a pass runs here, so no two of them ever nest
static void irq_handler(PWMI_t *pwmi)
{
  if(!(pwmi->reg->SR & TIM_SR_TIF)) return;
  pwmi->_edges++; // what `PWMI_Loop` watches for a silent channel
  run(pwmi);
}

// CH3 and CH4 drive no slave trigger, so their edge restarts the counter and its prescaler
// here, as the slave controller does for CH1 and CH2, and pends the timer interrupt,
// whatever priority a shared EXTI vector got
static void trigger(PWMI_t *pwmi) { pwmi->reg->EGR = TIM_EGR_UG | TIM_EGR_TG; }

// Longest period the counter can still express, which is the point where waiting any
// longer tells us nothing new. Taken from `ARR` so it follows the configured span
static float timeout_max_ms(PWMI_t *pwmi)
{
  return (float)pwmi->prescaler * (float)pwmi->reg->ARR * 1000.0f / (float)SystemCoreClock;
}

static void begin(PWMI_t *pwmi)
{
  for(uint8_t chan = TIM_CH1; chan <= TIM_CH4; chan++) {
    pwmi->frequency[chan] = NaN;
    pwmi->duty[chan] = NaN;
  }
  RCC_EnableTIM(pwmi->reg);
  if(!pwmi->prescaler) pwmi->prescaler = 1;
  pwmi->reg->PSC = pwmi->prescaler - 1;
  pwmi->reg->ARR = TIM_Is32bit(pwmi->reg) ? 0xFFFFFFFF : 0xFFFF;
  // The edge of a CH3 or CH4 pin comes through an interrupt of its own, armed for its turn
  for(uint8_t i = 0; i < 2; i++) {
    TIM_CHx_t pin = pwmi->channel[TIM_CH3 + i];
    if(!pin) continue;
    EXTI_t *trig = &pwmi->_trig[i];
    trig->port = TIM_CHx_MAP[pin].port;
    trig->pin = TIM_CHx_MAP[pin].pin;
    trig->rise_detect = true;
    trig->fall_detect = false;
    trig->irq_priority = pwmi->irq_priority;
    trig->RiseHandler = (EXTI_Handler_t)trigger;
    trig->rise_arg = pwmi;
    EXTI_Init(trig);
  }
  // Plain push-pull mapping like `pwm.c`: the front end defines the idle level,
  // and an internal pull-up would fight the opto-isolated inputs of the boards
  for(uint8_t chan = TIM_CH1; chan <= TIM_CH4; chan++) {
    if(pwmi->channel[chan]) GPIO_InitAlternate(&TIM_CHx_MAP[pwmi->channel[chan]], false);
  }
  IRQ_EnableTIM(pwmi->reg, pwmi->irq_priority, (IRQ_Handler_t)irq_handler, pwmi);
  if(!pwmi->threshold) {
    if(TIM_Is32bit(pwmi->reg)) pwmi->threshold = 0xFFFFFF;
    else pwmi->threshold = 0xFFFF;
  }
  if(!pwmi->timeout_ms) pwmi->timeout_ms = (uint32_t)timeout_max_ms(pwmi);
}

// The software state goes first: a trigger latched during the previous pass would fire
// the handler the moment `TIE` is unmasked, and it must not land mid-reset
static void reset(PWMI_t *pwmi)
{
  pwmi->_count = PWMI_CONFIG_NOT_READY;
  pwmi->_inc = TIM_CH1;
  pwmi->_chan = TIM_CH1;
  for(uint8_t chan = TIM_CH1; chan <= TIM_CH4; chan++) {
    pwmi->_reload[chan] = 0;
    pwmi->_value[chan] = 0;
  }
  pwmi->reg->SR = ~TIM_SR_TIF;
  pwmi->reg->CR1 |= TIM_CR1_CEN;
  pwmi->reg->DIER |= TIM_DIER_TIE;
}

// The counter restarts at the edge itself, so this step leaves it alone:
// a reset here would come late by the latency of the interrupt and shorten the next period
static void run(PWMI_t *pwmi)
{
  // `_inc` already points at the next candidate,
  // so the samples arriving now belong to `_chan`.
  // Both the accumulator slot and the register roles follow the active channel
  TIM_Channel_t chan = pwmi->_chan;
  // The first trigger after a reconfiguration still carries the previous channel's
  // capture, and the sentinel marks the round where nothing has been configured yet
  if(pwmi->_count && pwmi->_count != PWMI_CONFIG_NOT_READY) {
    // The channel that drives the trigger captures the period,
    // its partner captures the pulse,
    // so the two registers swap roles between the odd and the even channel
    switch(chan) {
      case TIM_CH1:
        pwmi->_reload[chan] += pwmi->reg->CCR1; pwmi->_value[chan] += pwmi->reg->CCR2; break;
      case TIM_CH2:
        pwmi->_reload[chan] += pwmi->reg->CCR2; pwmi->_value[chan] += pwmi->reg->CCR1; break;
      case TIM_CH3:
        pwmi->_reload[chan] += pwmi->reg->CCR3; pwmi->_value[chan] += pwmi->reg->CCR4; break;
      case TIM_CH4:
        pwmi->_reload[chan] += pwmi->reg->CCR4; pwmi->_value[chan] += pwmi->reg->CCR3; break;
      default: break;
    }
  }
  bool more = pwmi->oversampling
    ? pwmi->_count < pwmi->oversampling
    : pwmi->_count != PWMI_CONFIG_NOT_READY && pwmi->_reload[chan] < pwmi->threshold;
  if(more) pwmi->_count++;
  else {
    // The sentinel is not a sample count and would scale the reported frequency by 0xFFFF
    if(pwmi->_count != PWMI_CONFIG_NOT_READY) pwmi->_oversampling[chan] = pwmi->_count;
    pwmi->_count = 0;
    while(pwmi->_inc <= TIM_CH4 && !pwmi->channel[pwmi->_inc]) pwmi->_inc++;
    switch(pwmi->_inc) {
      case TIM_CH1:
        pwmi->reg->CCER = 0;
        pwmi->reg->CCMR1 = TIM_CCMR1_CC1S_0
          | TIM_CCMR1_CC2S_1
          | (pwmi->filter << TIM_CCMR1_IC1F_Pos)
          | (pwmi->filter << TIM_CCMR1_IC2F_Pos);
        pwmi->reg->CCMR2 = 0;
        pwmi->reg->CCER = TIM_CCER_CC2P | TIM_CCER_CC1E | TIM_CCER_CC2E;
        pwmi->reg->SMCR = TIM_SMCR_TS_2 | TIM_SMCR_TS_0 | TIM_SMCR_SMS_2;
        break;
      case TIM_CH2:
        pwmi->reg->CCER = 0;
        pwmi->reg->CCMR1 = TIM_CCMR1_CC1S_1
          | TIM_CCMR1_CC2S_0
          | (pwmi->filter << TIM_CCMR1_IC1F_Pos)
          | (pwmi->filter << TIM_CCMR1_IC2F_Pos);
        pwmi->reg->CCMR2 = 0;
        pwmi->reg->CCER = TIM_CCER_CC1P | TIM_CCER_CC1E | TIM_CCER_CC2E;
        pwmi->reg->SMCR = TIM_SMCR_TS_2 | TIM_SMCR_TS_1 | TIM_SMCR_SMS_2;
        break;
      case TIM_CH3:
        pwmi->reg->CCER = 0;
        // CH3 and CH4 cannot drive the slave trigger,
        // so the counter is restarted by `trigger` instead.
        // The reset from TI1 or TI2 has to go:
        // a signal still present on the CH1 or CH2 pin keeps zeroing the counter here
        pwmi->reg->SMCR = 0;
        pwmi->reg->CCMR1 = 0;
        pwmi->reg->CCMR2 = TIM_CCMR2_CC3S_0
          | TIM_CCMR2_CC4S_1
          | (pwmi->filter << TIM_CCMR2_IC3F_Pos)
          | (pwmi->filter << TIM_CCMR2_IC4F_Pos);
        pwmi->reg->CCER = TIM_CCER_CC4P | TIM_CCER_CC3E | TIM_CCER_CC4E;
        EXTI_On(&pwmi->_trig[0]);
        break;
      case TIM_CH4:
        if(pwmi->channel[TIM_CH3]) EXTI_Off(&pwmi->_trig[0]);
        pwmi->reg->CCER = 0;
        pwmi->reg->SMCR = 0;
        pwmi->reg->CCMR1 = 0;
        pwmi->reg->CCMR2 = TIM_CCMR2_CC3S_1
          | TIM_CCMR2_CC4S_0
          | (pwmi->filter << TIM_CCMR2_IC3F_Pos)
          | (pwmi->filter << TIM_CCMR2_IC4F_Pos);
        pwmi->reg->CCER = TIM_CCER_CC3P | TIM_CCER_CC3E | TIM_CCER_CC4E;
        EXTI_On(&pwmi->_trig[1]);
        break;
      default:
        pwmi->reg->DIER &= ~TIM_DIER_TIE;
        pwmi->reg->CR1 &= ~TIM_CR1_CEN;
        if(pwmi->channel[TIM_CH3]) EXTI_Off(&pwmi->_trig[0]);
        if(pwmi->channel[TIM_CH4]) EXTI_Off(&pwmi->_trig[1]);
        pwmi->_inc = TIM_CH1;
        return;
    }
    pwmi->_chan = pwmi->_inc;
    pwmi->_inc++;
  }
  // Writing zero clears a flag and writing one leaves it alone, so assigning the mask
  // cannot drop an event the hardware raised while this handler was running
  pwmi->reg->SR = ~TIM_SR_TIF;
}

// A silent channel never raises a trigger, so the sequence is pushed on by hand:
// its partial sum is dropped and the sentinel steers the next run into the advance path
static void skip(PWMI_t *pwmi)
{
  TIM_Channel_t chan = pwmi->_chan;
  pwmi->_reload[chan] = 0;
  pwmi->_value[chan] = 0;
  pwmi->_count = PWMI_CONFIG_NOT_READY;
  run(pwmi);
}

// The trigger interrupt stays enabled for the whole pass
// and is switched off only once the last configured channel has been measured
static bool is_running(PWMI_t *pwmi)
{
  return (pwmi->reg->DIER & TIM_DIER_TIE) != 0;
}

static void publish_frequency(PWMI_t *pwmi, TIM_Channel_t chan)
{
  uint16_t ovs = pwmi->_oversampling[chan];
  if(!pwmi->_reload[chan]) {
    pwmi->frequency[chan] = NaN;
    return;
  }
  // `_reload` holds `ovs` full periods measured in prescaled timer ticks
  pwmi->frequency[chan] = (float)SystemCoreClock * ovs / pwmi->prescaler / pwmi->_reload[chan];
}

static void publish_duty(PWMI_t *pwmi, TIM_Channel_t chan)
{
  if(!pwmi->_reload[chan]) {
    pwmi->duty[chan] = NaN;
    return;
  }
  pwmi->duty[chan] = 100.0f * pwmi->_value[chan] / pwmi->_reload[chan];
}

//--------------------------------------------------------------------------------------------- API

void PWMI_Init(PWMI_t *pwmi)
{
  begin(pwmi);
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  reset(pwmi);
  run(pwmi);
  __set_PRIMASK(primask);
  pwmi->_timeout_tick = tick_keep(pwmi->timeout_ms);
  pwmi->_init = true;
}

bool PWMI_Loop(PWMI_t *pwmi)
{
  if(!pwmi->_init) return false;
  // An edge moves the deadline on, so a channel gone silent runs it out
  uint32_t edges = pwmi->_edges;
  if(edges != pwmi->_edges_seen) {
    pwmi->_edges_seen = edges;
    pwmi->_timeout_tick = tick_keep(pwmi->timeout_ms);
  }
  // `run` belongs to the timer interrupt for the whole pass, so the steps of the thread
  // mask interrupts to keep a trigger from landing mid-step. The publish loop stays outside:
  // the pass is over by then and nothing mutates the state it reads
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  // Only a sequence still in progress can stall: once it ends there is nothing to skip
  bool stalled = is_running(pwmi) && tick_over(&pwmi->_timeout_tick);
  if(stalled) skip(pwmi);
  bool done = !is_running(pwmi);
  __set_PRIMASK(primask);
  if(stalled) pwmi->_timeout_tick = tick_keep(pwmi->timeout_ms);
  if(!done) return false;
  for(uint8_t chan = TIM_CH1; chan <= TIM_CH4; chan++) {
    publish_frequency(pwmi, chan);
    publish_duty(pwmi, chan);
  }
  primask = __get_PRIMASK();
  __disable_irq();
  reset(pwmi);
  run(pwmi);
  __set_PRIMASK(primask);
  pwmi->_timeout_tick = tick_keep(pwmi->timeout_ms);
  return true;
}

//-------------------------------------------------------------------------------------------------
