// hal/stm32g4/itf/uart_g4.h

#ifndef UART_G4_H_
#define UART_G4_H_

#include "gpio.h"

//-------------------------------------------------------------------------------------------------

// Pins of STM32G474 in LQFP64
typedef enum {
  UART_TX_None = 0,
  UART1_TX_PA9, UART1_TX_PB6, UART1_TX_PC4, UART2_TX_PA2, UART2_TX_PA14, UART2_TX_PB3,
  UART3_TX_PB9, UART3_TX_PB10, UART3_TX_PC10, UART4_TX_PC10, UART5_TX_PC12, LPUART1_TX_PA2,
  LPUART1_TX_PB11, LPUART1_TX_PC1,
} UART_TX_t;

typedef enum {
  UART_RX_None = 0,
  UART1_RX_PA10, UART1_RX_PB7, UART1_RX_PC5, UART2_RX_PA3, UART2_RX_PA15, UART2_RX_PB4,
  UART3_RX_PB8, UART3_RX_PB11, UART3_RX_PC11, UART4_RX_PC11, UART5_RX_PD2, LPUART1_RX_PA3,
  LPUART1_RX_PB10, LPUART1_RX_PC0,
} UART_RX_t;

//-------------------------------------------------------------------------------------------------

#endif
