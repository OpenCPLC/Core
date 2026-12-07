// hal/stm32g4/itf/usb_g4.h

#ifndef USB_G4_H_
#define USB_G4_H_

#include <stm32g4xx.h>

//-------------------------------------------------------------------------------------------------

#define USB_PRESENT 1
#define USB_PMA_SIZE 1024  // packet memory [B], `16`-bit access without gaps
#define USB_PMA_TABLE 64   // buffer table at offset `0`: `4` halfwords for `8` endpoints

//-------------------------------------------------------------------------------------------------

#endif
