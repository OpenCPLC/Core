// .tests/g474/tests.h

/**
 * Case lists of the STM32G4 tests, one per module group, each run by `TEST_Suite`.
 * The jumpers they need are listed in `main.c`.
 */
#ifndef TESTS_H_
#define TESTS_H_

#include <stdint.h>

void cases_clock(void);
void cases_vrts(void);
void cases_uart(void);
void cases_exti(void);
void cases_cap(void);
void cases_crc(void);
void cases_rtc(void);
void cases_flash(void);
void cases_sleep(void);
void cases_adc(void);
void cases_rng(void);

// Thread that keeps the FPU busy with values of its own while the case of it runs,
// misses counted in `TestsFpuMisses`.
void tests_fpu_noise(void);
extern volatile uint32_t TestsFpuMisses;

// FPU registers loaded from `base` on and left to sit, the ones that changed counted:
// `s16-s31` over `rounds` calls of `let`, `s0-s15` over `loops` rounds of a busy loop
uint32_t fpu_hold(uint32_t base, uint32_t rounds);
uint32_t fpu_spin(uint32_t base, uint32_t loops);

#endif
