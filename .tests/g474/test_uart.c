// .tests/g474/test_uart.c

/**
 * UART of STM32G4 with DMA and the hardware receiver timeout, without and with its FIFO,
 * through a jumper: USART1 sends from PA9 and takes the frame back on PA10.
 * The console on USART2 is the other half of the check, every line of the tests goes over it.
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

// As many bytes as the FIFO holds
static const uint8_t FRAME[8] = { 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38 };

static bool frame_ready(void *uart) { return UART_Size(uart) > 0; }

// Next frame within `wait_ms`, `true` when it is `data` whole and unchanged
static bool frame_back(const uint8_t *data, uint16_t len, uint32_t wait_ms)
{
  static uint8_t back[sizeof(rx_memory)];
  if(timeout(wait_ms, frame_ready, &loop)) return false;
  uint16_t size = UART_Read(&loop, back);
  return size == len && !memcmp(back, data, len);
}

// One frame out and back, `true` when it returned whole and unchanged
static bool round_trip(const uint8_t *data, uint16_t len)
{
  UART_Skip(&loop);
  if(UART_Send(&loop, data, len)) return false;
  return frame_back(data, len, 100);
}

// The port again, with its FIFO at `baud`, and nothing waiting in the ring
static void fifo_init(uint32_t baud)
{
  loop.fifo = true;
  loop.baud = baud;
  UART_ReInit(&loop);
  UART_Clear(&loop);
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

// The frame comes back and its receiver timeout runs out, all while interrupts wait
static void fifo_keeps_a_frame_while_interrupts_wait(void)
{
  fifo_init(921600);
  TEST_Check(loop.fifo, "USART1 has a FIFO");
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  (void)UART_Send(&loop, FRAME, sizeof(FRAME));
  uint32_t guard = 1000000;
  while(guard && !(loop.reg->ISR & USART_ISR_RTOF)) guard--;
  __set_PRIMASK(primask);
  TEST_Check(frame_back(FRAME, sizeof(FRAME), 100), "8 bytes back as one frame");
  TEST_Check(round_trip(FRAME, sizeof(FRAME)), "next frame back whole");
}

static void fifo_frees_the_port_after_the_last_bit(void)
{
  fifo_init(921600);
  TEST_Check(UART_Send(&loop, FRAME, sizeof(FRAME)) == OK, "transfer started");
  uint32_t guard = 1000000;
  while(guard && UART_IsBusy(&loop)) guard--;
  TEST_Check(UART_IsFree(&loop) && UART_SendCompleted(&loop), "free once the last bit left");
}

// At 600 baud the FIFO takes 133ms to empty, longer than the guard of one byte
static void polled_send_waits_out_the_fifo(void)
{
  fifo_init(600);
  TEST_Check(UART_SendPolled(&loop, FRAME, sizeof(FRAME)) == OK, "polled out at 600 baud");
  TEST_Check(frame_back(FRAME, sizeof(FRAME), 500), "8 bytes back, kept in the FIFO meanwhile");
}

void cases_uart(void)
{
  TEST(frames_return_through_the_jumper);
  TEST(fifo_keeps_a_frame_while_interrupts_wait);
  TEST(fifo_frees_the_port_after_the_last_bit);
  TEST(polled_send_waits_out_the_fifo);
}
