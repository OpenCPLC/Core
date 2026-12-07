// hal/stm32g4/sys/pwr_g4.h

#ifndef PWR_G4_H_
#define PWR_G4_H_

#include <stdint.h>
#include <stdbool.h>

//--------------------------------------------------------------------------------------- WakeupPin

typedef enum {
  PWR_Wakeup_PA0 = 0,   // WKUP1
  PWR_Wakeup_PC13 = 1,  // WKUP2
  PWR_Wakeup_PE6 = 2,   // WKUP3
  PWR_Wakeup_PA2 = 3,   // WKUP4
  PWR_Wakeup_PC5 = 4,   // WKUP5
} PWR_WakeupPin_t;

//------------------------------------------------------------------------------------ System clock

// PLL from HSI16 at 170MHz, the top of the family: 16MHz / 4 × 85 / 2, regulator in boost
uint32_t RCC_170MHz(void);

//-------------------------------------------------------------------------------------------------

#endif
