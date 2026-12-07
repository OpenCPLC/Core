// hal/stm32g0/itf/uart_g0.h

#ifndef UART_G0_H_
#define UART_G0_H_

#include "gpio.h"

//-------------------------------------------------------------------------------------------------

typedef enum {
  UART_TX_None = 0,
  UART1_TX_PA9,
  UART1_TX_PB6,
  UART1_TX_PC4,
  UART2_TX_PA2,
  UART2_TX_PA14,
  UART2_TX_PD5,
  UART3_TX_PB2,
  UART3_TX_PB8,
  UART3_TX_PB10,
  UART3_TX_PC4,
  UART3_TX_PC10,
  UART3_TX_PD8,
  UART4_TX_PA0,
  UART4_TX_PC10,
  LPUART1_TX_PA2,
  LPUART1_TX_PB11,
  LPUART1_TX_PC1,
  #ifdef LPUART2
  LPUART2_TX_PA14,
  LPUART2_TX_PB6,
  LPUART2_TX_PC0,
  LPUART2_TX_PC6,
  LPUART2_TX_PF2
  #endif
} UART_TX_t;

typedef enum {
  UART_RX_None = 0,
  UART1_RX_PA10,
  UART1_RX_PB7,
  UART1_RX_PC5,
  UART2_RX_PA3,
  UART2_RX_PA15,
  UART2_RX_PD6,
  UART3_RX_PB0,
  UART3_RX_PB9,
  UART3_RX_PB11,
  UART3_RX_PC5,
  UART3_RX_PC11,
  UART3_RX_PD9,
  UART4_RX_PA1,
  UART4_RX_PC11,
  LPUART1_RX_PA3,
  LPUART1_RX_PB10,
  LPUART1_RX_PC0,
  #ifdef LPUART2
  LPUART2_RX_PA13,
  LPUART2_RX_PB7,
  LPUART2_RX_PC1,
  LPUART2_RX_PC7,
  LPUART2_RX_PF3
  #endif
} UART_RX_t;

//-------------------------------------------------------------------------------------------------

#endif
