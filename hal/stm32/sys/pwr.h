// hal/stm32/sys/pwr.h

#ifndef PWR_H_
#define PWR_H_

#include <stdbool.h>
#include <stdint.h>
#include "xdef.h"

#if defined(STM32G0)
  #include <stm32g0xx.h>
  #include "pwr_g0.h"
#elif defined(STM32WB)
  #include <stm32wbxx.h>
  #include "pwr_wb.h"
#elif defined(STM32G4)
  #include <stm32g4xx.h>
  #include "pwr_g4.h"
#endif

//------------------------------------------------------------------------------- RCC: Clock enable

void RCC_EnableTIM(TIM_TypeDef *tim);
void RCC_EnableGPIO(GPIO_TypeDef *gpio);
void RCC_EnableUART(USART_TypeDef *uart);
void RCC_DisableUART(USART_TypeDef *uart);

/**
 * @brief Port able to wake the core out of Stop on a received byte: its kernel clock
 *   from HSI16, kept running through Stop, and its EXTI line open.
 * @param[in] uart USART peripheral
 * @return Kernel clock of the port [Hz], `0` for a port without the wakeup
 */
uint32_t RCC_WakeupUART(USART_TypeDef *uart);

void RCC_EnableI2C(I2C_TypeDef *i2c);
void RCC_DisableI2C(I2C_TypeDef *i2c);
void RCC_EnableSPI(SPI_TypeDef *spi);
void RCC_EnableDMA(DMA_TypeDef *dma);
void RCC_EnableCRC(void);
void RCC_EnableRNG(void);

// USB controller clock: `HSI48` trimmed by `CRS` on bus SOF, transceiver supply valid
void RCC_EnableUSB(void);

//------------------------------------------------------------------------------- RCC: System clock

// Every setter returns the resulting `SystemCoreClock` [Hz]
uint32_t RCC_GetClock(void);

/**
 * @brief Run from the crystal.
 * @param[in] xtal_Hz Crystal frequency `4..48MHz`, on STM32WB the 32MHz of HSE32
 * @return Resulting system clock [Hz], `0` leaves the clock as it was:
 *   a frequency out of range or a crystal that does not start
 */
uint32_t RCC_SetHSE(uint32_t xtal_Hz);

/**
 * @brief Run from the PLL: `source / m × n / r`, `hse_Hz` of `0` picks HSI16.
 * @param[in] hse_Hz Crystal frequency, `0` = HSI16 as the PLL source
 * @param[in] m Input divider `1..8`, on STM32G4 `1..16`
 * @param[in] n Multiplier `8..86`, on STM32WB `6..127`, on STM32G4 `8..127`
 * @param[in] r Output divider `2..8`, on STM32G4 `2`, `4`, `6` or `8`
 * @return Resulting system clock [Hz], `0` leaves the clock as it was:
 *   a setting out of the limits of the reference manual and the datasheet,
 *   or a crystal that does not start
 */
uint32_t RCC_SetPLL(uint32_t hse_Hz, uint8_t m, uint8_t n, uint8_t r);

uint32_t RCC_2MHz(void);
uint32_t RCC_16MHz(void);
uint32_t RCC_48MHz(void);
uint32_t RCC_64MHz(void);

/**
 * @brief Fastest clock a bootloader takes for a moment, undone by `RCC_ResetClock`:
 *   MSI 48MHz on WB, which leaves HSI16 and the PLL untouched, PLL 64MHz on G0,
 *   PLL 170MHz on G4.
 * @return Resulting system clock [Hz]
 */
uint32_t RCC_BootClock(void);

/**
 * @brief Clock of a reset: MSI 4MHz on WB, HSI16 on G0 and G4, range 1, no wait state, PLL off.
 *   A bootloader leaves it behind, so an image starts the same under any of them.
 * @return Resulting system clock [Hz]
 */
uint32_t RCC_ResetClock(void);

//---------------------------------------------------------------------------------------- PWR: Run

typedef enum {
  PWR_SleepMode_Stop0 = 0,
  PWR_SleepMode_Stop1 = 1,
  PWR_SleepMode_Stop2 = 2, // WB only, G0 maps it to Stop1
  PWR_SleepMode_StandbySRAM = 3,
  PWR_SleepMode_Standby = 4,
  PWR_SleepMode_Shutdown = 5,
  PWR_SleepMode_Error = 6
} PWR_SleepMode_t;

typedef enum {
  PWR_Edge_Rising = 0,
  PWR_Edge_Falling = 1
} PWR_Edge_t;

// Wakeup pin bits for `PWR_Shutdown`, numbering after the reference manual
typedef enum {
  PWR_Wakeup_Pin1 = (1 << 0),
  PWR_Wakeup_Pin2 = (1 << 1),
  PWR_Wakeup_Pin3 = (1 << 2),
  PWR_Wakeup_Pin4 = (1 << 3),
  PWR_Wakeup_Pin5 = (1 << 4)
} PWR_Wakeup_t;

// System reset
void PWR_Reset(void);

/**
 * @brief Enter a low-power mode, returns on wakeup.
 *   Stop returns with the system clock it found.
 * @param[in] mode Mode, `PWR_SleepMode_Error` is refused
 */
void PWR_Sleep(PWR_SleepMode_t mode);

/**
 * @brief Sleep until an interrupt or `ms`, timed by LPTIM1 on the LSE crystal of `RTC_Init`.
 *   A periodic interrupt left running ends it early, so a system tick stops first.
 *   Stop 1 keeps the system clock it found, and only a wakeup source ends it.
 *   LPTIM1 belongs to this function and counts without a stop from its first call on,
 *   so a sleep is the difference of two reads and none of it goes uncounted.
 *   Called with interrupts masked, it lets them run before the sleep.
 *   The LPTIM1 vector stays off, and on STM32G0, where TIM6 and DAC share it,
 *   its handler clears the compare match.
 * @param[in] ms Longest sleep [ms], up to 1.9s
 * @param[in] stop Stop 1 instead of Sleep: timers, DMA and the ADC stop with the clock
 * @return Time asleep [µs], `0` without the LSE crystal or under 2ms
 */
uint32_t PWR_Idle(uint32_t ms, bool stop);

/**
 * @brief Sleep as `PWR_Idle` does, with the system tick stopped, until an edge of a later tick.
 *   The ticks then keep the time of the crystal.
 *   Called with interrupts on, it returns with them masked:
 *   add the ticks to the ticker, then let interrupts run.
 *   Any interrupt since the last `__WFE` skips the sleep, so none is slept over
 *   when `__SEV` and `__WFE` go first, then the check for work, then this call.
 *   It may also come back before a sleep, while LPTIM1 takes a new match for a few periods of LSE.
 *   Without the LSE crystal, with a tick other than 1ms, or under 2 ticks,
 *   the system tick runs on and ends the sleep.
 * @param[in] ticks Edges of the tick until the wake, a second of them at most
 * @param[in] Stop Asked right before the sleep, interrupts masked: Stop 1 instead of Sleep
 * @return Ticks to add
 */
uint32_t PWR_IdleTicks(uint64_t ticks, bool (*Stop)(void));

/**
 * @brief Family side of `PWR_Idle` and `PWR_Sleep`: Stop 1 set for the next deep sleep.
 * @return What `PWR_StopExit` takes to bring the system clock back
 */
uint32_t PWR_StopEnter(void);

// Family side of `PWR_Idle` and `PWR_Sleep`: back to the system clock `PWR_StopEnter` saved
void PWR_StopExit(uint32_t state);

/**
 * @brief Arm a wakeup pin for the standby and shutdown modes.
 * @param[in] pin Pin, family enum
 * @param[in] edge Active edge
 */
void PWR_SetWakeup(PWR_WakeupPin_t pin, PWR_Edge_t edge);

/**
 * @brief Enter shutdown: the lowest power state, RAM lost, exit is a reset.
 *   LSI dies with it, so an armed watchdog stays silent.
 *   On STM32WB this is only legal before CPU2 is booted. Once the wireless core has
 *   started, reset the system and call again early in boot; CPU2 cannot be forced into
 *   Shutdown by CPU1.
 * @param[in] wakeup_mask Wakeup pins to arm (`PWR_Wakeup_...`)
 * @param[in] falling_mask Bits of `wakeup_mask` that wake on the falling edge
 * @return Nothing on success, the system is off; `ERR` when STM32WB CPU2 is already
 *   booted or the option bytes request a reset on Shutdown entry
 */
status_t PWR_Shutdown(uint8_t wakeup_mask, uint8_t falling_mask);

//--------------------------------------------------------------------------- PWR: Backup registers

// Registers in the domain `VBAT` keeps alive: their content outlives every reset
// and shutdown itself, so a state can wait there for the next boot.
// Five is what every supported family has.
typedef enum {
  BKPR_0 = 0, BKPR_1, BKPR_2, BKPR_3, BKPR_4
} BKPR_t;

/**
 * @brief Store a value that outlives resets and shutdown.
 *   The backup domain must be unlocked, which `RTC_Init` does.
 * @param[in] reg Register to write
 * @param[in] value Value to keep
 */
void BKPR_Write(BKPR_t reg, uint32_t value);

/**
 * @brief Read a value left in the backup domain.
 * @param[in] reg Register to read
 * @return Stored value, zero once a power-on has reset the domain
 */
uint32_t BKPR_Read(BKPR_t reg);

// Reset the backup domain (`RCC_BDCR`, RTC, backup registers) after a power-on reset,
// the one event that can corrupt it; a no-op after every other reset.
void BKP_DomainReset(void);

//---------------------------------------------------------------------------------- IWDG: Watchdog

// Watchdog tick per count: LSI 32kHz through the prescaler, 4096 counts top out at 32.7s
typedef enum {
  IWDG_Time_125us = 0,
  IWDG_Time_250us = 1,
  IWDG_Time_500us = 2,
  IWDG_Time_1ms = 3,
  IWDG_Time_2ms = 4,
  IWDG_Time_4ms = 5,
  IWDG_Time_8ms = 6
} IWDG_Time_t;

/**
 * @brief Arm the independent watchdog; from then on only a reset stops it.
 *   The countdown pauses while a debugger halts the core.
 * @param[in] prescaler Tick per count (`IWDG_Time_...`)
 * @param[in] reload Counts until reset, up to `4095`
 */
void IWDG_Init(IWDG_Time_t prescaler, uint16_t reload);

/**
 * @brief Arm the watchdog by timeout: the smallest tick that covers it.
 * @param[in] timeout_ms Time without a refresh that resets [ms], up to `32760`
 */
void IWDG_Init_ms(uint32_t timeout_ms);

// Reload the countdown, call more often than the timeout
void IWDG_Refresh(void);

// `true` when the last reset came from the watchdog; reset flags latch on first read
bool IWDG_WasReset(void);

//---------------------------------------------------------------------------- BOR: Brown-out reset

// Brown-out reset threshold, stored in option bytes (`FLASH->OPTR`), non-volatile.
// A higher level resets earlier on a supply droop, before the core enters an undefined
// state. `BOR_Level_1V7` leaves only the always-on power-down detector. Voltages approximate.
typedef enum {
  BOR_Level_1V7 = 0,  // ~1.7V power-down only, always on
  BOR_Level_2V0 = 1,  // rising ~2.0V
  BOR_Level_2V2 = 2,  // rising ~2.2V
  BOR_Level_2V5 = 3,  // rising ~2.5V
  BOR_Level_2V8 = 4   // rising ~2.8V
} BOR_Level_t;

// Threshold programmed in the option bytes
BOR_Level_t BOR_GetLevel(void);

/**
 * @brief Program the brownout threshold option byte when it differs from `level`.
 *   The write relaunches the option bytes, which resets the system: the call never
 *   returns in that case and the next boot reads the new level back. Call early,
 *   on STM32WB before the CPU2 boots, so no flash arbitration is in play.
 * @param[in] level Requested threshold
 * @return `OK` when the level matches already, `ERR` when flash refuses the write
 */
status_t BOR_SetLevel(BOR_Level_t level);

// `true` when the last reset came from a brown-out; reset flags latch on first read
bool BOR_WasReset(void);

//-------------------------------------------------------------------------------------------------
#endif
