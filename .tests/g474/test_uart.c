// .tests/g474/test_uart.c

/**
 * UART of STM32G4 with DMA and the hardware receiver timeout, through a jumper:
 * USART1 sends from PA9 and takes the frame back on PA10.
 * The console on LPUART1 is the other half of the check, every line of the tests goes over it.
 */
#include <string.h>

#include <test.h>
#include <vrts.h>
#include <uart.h>

#include "tests.h"

//---------------------------------------------------------------------------------------- Internal

static uint8_t rx_memory[600];
static BUFF_t rx_buff = {
  .memory = rx_memory,
  .size = sizeof(rx_memory),
};

static UART_t loop = {
  .reg = USART1,
  .tx = UART1_TX_PA9,
  .rx = UART1_RX_PA10,
  .dma = DMA_CH2,
  .irq_priority = IRQ_Priority_Medium,
  .UART_Preset(921600),
  .timeout = 40,
  .buff = &rx_buff,
};

static bool frame_ready(void *uart) { return UART_Size(uart) > 0; }

// One frame out and back, `true` when it returned whole and unchanged
static bool round_trip(const uint8_t *data, uint16_t len)
{
  static uint8_t back[sizeof(rx_memory)];
  UART_Skip(&loop);
  if(UART_Send(&loop, data, len)) return false;
  if(timeout(100, frame_ready, &loop)) return false;
  uint16_t size = UART_Read(&loop, back);
  return size == len && !memcmp(back, data, len);
}

//------------------------------------------------------------------------------------------- Cases

static void frames_return_through_the_jumper(void)
{
  UART_Init(&loop);
  static uint8_t data[256];
  for(uint16_t i = 0; i < sizeof(data); i++) data[i] = (uint8_t)(i * 7 + 3);
  TEST_Check(round_trip(data, 1), "one byte back, jumper PA9 to PA10");
  TEST_Check(round_trip(data, sizeof(data)), "256 bytes back by DMA");
  for(uint8_t i = 0; i < 20; i++) TEST_Check(round_trip(data, 64 + i), "frame %u back", i);
}

void cases_uart(void)
{
  TEST(frames_return_through_the_jumper);
}
