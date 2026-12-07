// hal/stm32g4/itf/uart_g4.c

#include "uart.h"

//-------------------------------------------------------------------------------------------------

const GPIO_Map_t UART_TX_MAP[] = {
  [UART1_TX_PA9]    = { .port = GPIOA, .pin = 9,  .alternate = 7 },
  [UART1_TX_PB6]    = { .port = GPIOB, .pin = 6,  .alternate = 7 },
  [UART1_TX_PC4]    = { .port = GPIOC, .pin = 4,  .alternate = 7 },
  [UART2_TX_PA2]    = { .port = GPIOA, .pin = 2,  .alternate = 7 },
  [UART2_TX_PA14]   = { .port = GPIOA, .pin = 14, .alternate = 7 },
  [UART2_TX_PB3]    = { .port = GPIOB, .pin = 3,  .alternate = 7 },
  [UART3_TX_PB9]    = { .port = GPIOB, .pin = 9,  .alternate = 7 },
  [UART3_TX_PB10]   = { .port = GPIOB, .pin = 10, .alternate = 7 },
  [UART3_TX_PC10]   = { .port = GPIOC, .pin = 10, .alternate = 7 },
  [UART4_TX_PC10]   = { .port = GPIOC, .pin = 10, .alternate = 5 },
  [UART5_TX_PC12]   = { .port = GPIOC, .pin = 12, .alternate = 5 },
  [LPUART1_TX_PA2]  = { .port = GPIOA, .pin = 2,  .alternate = 12 },
  [LPUART1_TX_PB11] = { .port = GPIOB, .pin = 11, .alternate = 8 },
  [LPUART1_TX_PC1]  = { .port = GPIOC, .pin = 1,  .alternate = 8 },
};

const GPIO_Map_t UART_RX_MAP[] = {
  [UART1_RX_PA10]   = { .port = GPIOA, .pin = 10, .alternate = 7 },
  [UART1_RX_PB7]    = { .port = GPIOB, .pin = 7,  .alternate = 7 },
  [UART1_RX_PC5]    = { .port = GPIOC, .pin = 5,  .alternate = 7 },
  [UART2_RX_PA3]    = { .port = GPIOA, .pin = 3,  .alternate = 7 },
  [UART2_RX_PA15]   = { .port = GPIOA, .pin = 15, .alternate = 7 },
  [UART2_RX_PB4]    = { .port = GPIOB, .pin = 4,  .alternate = 7 },
  [UART3_RX_PB8]    = { .port = GPIOB, .pin = 8,  .alternate = 7 },
  [UART3_RX_PB11]   = { .port = GPIOB, .pin = 11, .alternate = 7 },
  [UART3_RX_PC11]   = { .port = GPIOC, .pin = 11, .alternate = 7 },
  [UART4_RX_PC11]   = { .port = GPIOC, .pin = 11, .alternate = 5 },
  [UART5_RX_PD2]    = { .port = GPIOD, .pin = 2,  .alternate = 5 },
  [LPUART1_RX_PA3]  = { .port = GPIOA, .pin = 3,  .alternate = 12 },
  [LPUART1_RX_PB10] = { .port = GPIOB, .pin = 10, .alternate = 8 },
  [LPUART1_RX_PC0]  = { .port = GPIOC, .pin = 0,  .alternate = 8 },
};

//-------------------------------------------------------------------------------------------------
