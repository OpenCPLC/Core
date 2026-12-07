// plc/io/dout.c

#include "dout.h"

#include "vrts.h"

//---------------------------------------------------------------------------------------- Internal

// Retained fields, each under a key of its own
typedef enum {
  DOUT_Field_Save,
  DOUT_Field_Value,
  DOUT_Field_Cycles
} DOUT_Field_t;

// Key of a retained field: djb2 of the channel name, one round more for the field,
// the same in every build.
static uint32_t dout_key(const DOUT_t *dout, DOUT_Field_t field)
{
  return hash_djb2(dout->name) * 33u + field;
}

// Field into the store, nothing without a store or a name.
// A write the store refuses leaves the value it held for the next start.
static void dout_retain(DOUT_t *dout, DOUT_Field_t field, uint32_t value)
{
  if(dout->eeprom && dout->name) (void)EEPROM_Write(dout->eeprom, dout_key(dout, field), value);
}

// Stored value of a field into `*var`, left as it is when absent
static void dout_restore(DOUT_t *dout, DOUT_Field_t field, uint32_t *var)
{
  *var = EEPROM_Read(dout->eeprom, dout_key(dout, field), *var);
}

static void relay_cycles_inc(DOUT_t *dout)
{
  dout->cycles++;
  dout_retain(dout, DOUT_Field_Cycles, dout->cycles);
}

static void save_value(DOUT_t *dout)
{
  if(dout->save) dout_retain(dout, DOUT_Field_Value, dout->value);
}

// Shared by `DOUT_Pulse` and `DOUT_PulseFreeze`, `_pulse` counts half-periods
static bool pulse_start(DOUT_t *dout, uint8_t count, uint16_t ton_ms, uint16_t toff_ms,
  uint16_t last_ms)
{
  if(dout->_pulse) return false;
  if(dout->relay && (ton_ms < DOUT_RELAY_STUN_ms || toff_ms < DOUT_RELAY_STUN_ms)) return false;
  if(count > UINT8_MAX / 2) return false;
  dout->_pulse = count * 2u;
  dout->_ton_ms = ton_ms;
  dout->_toff_ms = toff_ms;
  dout->_last_ms = last_ms;
  return true;
}

//-------------------------------------------------------------------------------------------- Init

void DOUT_Init(DOUT_t *dout)
{
  if(dout->eeprom && dout->name) {
    // A store that does not start needs no path of its own, each restore keeps the value set
    (void)EEPROM_Init(dout->eeprom);
    if(!dout->save) dout_restore(dout, DOUT_Field_Save, &dout->save);
    if(dout->save) dout_restore(dout, DOUT_Field_Value, &dout->value);
    if(dout->relay) dout_restore(dout, DOUT_Field_Cycles, &dout->cycles);
  }
  if(!dout->pwm) {
    dout->gpio.mode = GPIO_Mode_Output;
    GPIO_Init(&dout->gpio);
  }
}

void DOUT_Loop(DOUT_t *dout)
{
  if(tick_away(&dout->_stun)) return;
  if(dout->_pulse) {
    if(dout->relay && !DOUT_State(dout)) relay_cycles_inc(dout);
    if(dout->pwm) {
      // Flips against the level the channel holds now, `value` is where the sequence ends
      uint32_t level = DOUT_State(dout) ? 0 : dout->pwm->auto_reload;
      PWM_SetValue(dout->pwm, dout->channel, level);
    }
    else {
      GPIO_Tgl(&dout->gpio);
    }
    // Even half-periods are on, odd ones off, the last one holds `_last_ms`
    if(dout->_pulse == 1) dout->_stun = tick_keep(dout->_last_ms);
    else dout->_stun = tick_keep(dout->_pulse % 2 ? dout->_toff_ms : dout->_ton_ms);
    dout->_pulse--;
    return;
  }
  if(DOUT_State(dout) != dout->value) {
    if(dout->pwm) PWM_SetValue(dout->pwm, dout->channel, dout->value);
    else if(dout->value) {
      GPIO_Set(&dout->gpio);
      if(dout->relay) relay_cycles_inc(dout);
    }
    else {
      GPIO_Rst(&dout->gpio);
      dout->value = false;
    }
    if(dout->relay) dout->_stun = tick_keep(DOUT_RELAY_STUN_ms);
  }
}

//--------------------------------------------------------------------------------------------- PWM

float DOUT_GetFrequency(const DOUT_t *dout)
{
  if(!dout->pwm) return 0;
  return PWM_GetFrequency(dout->pwm);
}

float DOUT_SetFrequency(DOUT_t *dout, float frequency)
{
  if(!dout->pwm) return 0;
  return PWM_SetFrequency(dout->pwm, frequency);
}

float DOUT_GetDuty(const DOUT_t *dout)
{
  if(!dout->pwm) return NaN;
  return (float)dout->value * 100.0f / dout->pwm->auto_reload;
}

float DOUT_SetDuty(DOUT_t *dout, float duty)
{
  if(!dout->pwm) return NaN;
  duty = clamp(duty, 0.0f, 100.0f);
  uint32_t old_value = dout->pwm->value[dout->channel];
  PWM_SetValue(dout->pwm, dout->channel, duty * dout->pwm->auto_reload / 100.0f);
  dout->value = dout->pwm->value[dout->channel];
  if(old_value != dout->value) save_value(dout);
  return (float)dout->value * 100.0f / dout->pwm->auto_reload;
}

//------------------------------------------------------------------------------------------- Level

void DOUT_Set(DOUT_t *dout)
{
  if(dout->pwm) {
    if(dout->value == dout->pwm->auto_reload) return;
    dout->value = dout->pwm->auto_reload;
    PWM_SetValue(dout->pwm, dout->channel, dout->value);
  }
  else {
    if(dout->value) return;
    dout->value = true;
  }
  save_value(dout);
}

void DOUT_Rst(DOUT_t *dout)
{
  if(dout->pwm) {
    if(!dout->value) return;
    dout->value = 0;
    PWM_SetValue(dout->pwm, dout->channel, dout->value);
  }
  else {
    if(!dout->value) return;
    dout->value = false;
  }
  save_value(dout);
}

void DOUT_Tgl(DOUT_t *dout)
{
  if(dout->pwm) {
    if(dout->value) DOUT_Rst(dout);
    else DOUT_Set(dout);
  }
  else {
    dout->value = !dout->value;
    save_value(dout);
  }
}

void DOUT_Preset(DOUT_t *dout, bool value)
{
  if(value) DOUT_Set(dout);
  else DOUT_Rst(dout);
}

//------------------------------------------------------------------------------------------- Pulse

bool DOUT_Pulse(DOUT_t *dout, uint8_t count, uint16_t ton_ms, uint16_t toff_ms)
{
  return pulse_start(dout, count, ton_ms, toff_ms, toff_ms);
}

bool DOUT_PulseFreeze(DOUT_t *dout, uint8_t count, uint16_t ton_ms, uint16_t toff_ms,
  uint16_t freeze_ms)
{
  return pulse_start(dout, count, ton_ms, toff_ms, toff_ms + freeze_ms);
}

bool DOUT_State(const DOUT_t *dout)
{
  if(dout->pwm) return dout->pwm->value[dout->channel] != 0;
  return dout->gpio.set;
}

bool DOUT_IsPulse(const DOUT_t *dout)
{
  return dout->_pulse != 0;
}

//------------------------------------------------------------------------------------------ Retain

void DOUT_SaveValue(DOUT_t *dout, bool save)
{
  if(dout->eeprom && save != dout->save) {
    dout->save = save;
    dout_retain(dout, DOUT_Field_Save, dout->save);
  }
}

//-------------------------------------------------------------------------------------------------
