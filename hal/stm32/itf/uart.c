// hal/stm32/itf/uart.c

#include "uart.h"

//------------------------------------------------------------------------------------------ Config

// Loop turns a polled wait gives one byte: enough for 300 baud at 64MHz
#define UART_POLL_GUARD 1000000u

//---------------------------------------------------------------------------------------- Handlers

static void dma_handler(UART_t *uart)
{
  uint32_t tc_mask = DMA_ISR_TCIF(uart->_dma.pos);
  if(uart->_dma.reg->ISR & tc_mask) {
    uart->_dma.reg->IFCR = tc_mask;
    uart->reg->CR1 |= USART_CR1_TCIE;
    if(!uart->fifo) uart->_tx_busy = false; // a FIFO still sends the end of the transfer
  }
  if(uart->Callback) uart->Callback(uart->callback_arg);
}

static void irq_handler(UART_t *uart)
{
  uint32_t isr = uart->reg->ISR;
  uint32_t cr1 = uart->reg->CR1;
  // Framing, noise or parity error: the byte is drained, never pushed
  if(isr & (USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)) {
    uart->reg->ICR = USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
    (void)uart->reg->RDR;
    return;
  }
  // Byte past a full FIFO lost, its flag would hold the interrupt on
  if(isr & USART_ISR_ORE) uart->reg->ICR = USART_ICR_ORECF;
  if(isr & USART_ISR_RXNE_RXFNE) {
    BUFF_Push(uart->buff, (uint8_t)uart->reg->RDR);
    if(uart->tim) {
      TIM_ResetValue(uart->tim);
      TIM_Enable(uart->tim);
    }
    // A frame closes after its last byte, so its timeout waits for those still in the FIFO
    if(uart->fifo && (uart->reg->ISR & USART_ISR_RXNE_RXFNE)) isr &= ~USART_ISR_RTOF;
  }
  if((cr1 & USART_CR1_TCIE) && (isr & USART_ISR_TC)) {
    uart->reg->CR1 = cr1 & ~USART_CR1_TCIE;
    uart->reg->ICR = USART_ICR_TCCF;
    uart->_tc_pending = false;
    if(uart->fifo) uart->_tx_busy = false;
    if(uart->dir) GPIO_Rst(uart->dir);
  }
  if(isr & USART_ISR_RTOF) {
    uart->reg->ICR = USART_ICR_RTOCF;
    BUFF_Break(uart->buff);
  }
  if(uart->Callback) uart->Callback(uart->callback_arg);
}

// Frame closed by the timer of a port without the hardware receiver timeout.
// It counts from the last byte read, so bytes still in a FIFO open the next frame.
static void timeout_handler(UART_t *uart)
{
  BUFF_Break(uart->buff);
  if(uart->Callback) uart->Callback(uart->callback_arg);
}

//-------------------------------------------------------------------------------------------- Init

static void dma_setup(UART_t *uart)
{
  DMA_SetRegisters(uart->dma, &uart->_dma);
  RCC_EnableDMA(uart->_dma.reg);
  uart->_dma.mux->CCR &= ~DMAMUX_CxCR_DMAREQ_ID;
  switch((uint32_t)uart->reg) {
    case (uint32_t)USART1:    uart->_dma.mux->CCR |= DMAMUX_REQ_USART1_TX; break;
    #ifdef USART2
      case (uint32_t)USART2:  uart->_dma.mux->CCR |= DMAMUX_REQ_USART2_TX; break;
    #endif
    #ifdef USART3
      case (uint32_t)USART3:  uart->_dma.mux->CCR |= DMAMUX_REQ_USART3_TX; break;
    #endif
    #ifdef USART4
      case (uint32_t)USART4:  uart->_dma.mux->CCR |= DMAMUX_REQ_USART4_TX; break;
    #endif
    #ifdef UART4
      case (uint32_t)UART4:   uart->_dma.mux->CCR |= DMAMUX_REQ_UART4_TX; break;
    #endif
    #ifdef UART5
      case (uint32_t)UART5:   uart->_dma.mux->CCR |= DMAMUX_REQ_UART5_TX; break;
    #endif
    case (uint32_t)LPUART1:   uart->_dma.mux->CCR |= DMAMUX_REQ_LPUART1_TX; break;
    #ifdef LPUART2
      case (uint32_t)LPUART2: uart->_dma.mux->CCR |= DMAMUX_REQ_LPUART2_TX; break;
    #endif
    default: break;
  }
  DMA_ClearFlags(&uart->_dma);
  uart->_dma.cha->CCR = 0;
  uart->_dma.cha->CPAR = (uint32_t)&uart->reg->TDR;
  uart->_dma.cha->CCR = DMA_CCR_MINC | DMA_CCR_DIR | DMA_CCR_TCIE;
}

// Kernel clock dividers of `PRESC`, by code
static const uint16_t PRESC_DIV[] = { 1, 2, 4, 6, 8, 10, 12, 16, 32, 64, 128, 256 };

// `BRR` for `clock` divided by `div`, rounded
static uint64_t brr_of(uint64_t clock, uint32_t baud, uint16_t div)
{
  uint64_t step = (uint64_t)div * baud;
  return (clock + step / 2) / step;
}

// LPUART counts the baud in 1/256 of a clock, USART in whole clocks.
// A baud too slow for 20 bits of LPUART or 16 of USART takes the least `PRESC` divider that fits.
// Every other baud leaves `PRESC` at `0`.
// A port without the prescaler, a basic USART of STM32G0, reads `0` back and stays undivided.
static void set_baudrate(UART_t *uart, uint32_t clock_Hz)
{
  bool lpuart = uart->reg == LPUART1;
  #ifdef LPUART2
    lpuart |= uart->reg == LPUART2;
  #endif
  uint64_t clock = lpuart ? (uint64_t)clock_Hz * 256 : clock_Hz;
  uint32_t limit = lpuart ? 0xFFFFFu : 0xFFFFu;
  uint32_t baud = uart->baud;
  uint8_t code = 0;
  while(code + 1u < array_len(PRESC_DIV) && brr_of(clock, baud, PRESC_DIV[code]) > limit) code++;
  if(code || uart->reg->PRESC) {
    uart->reg->PRESC = code;
    code = (uint8_t)uart->reg->PRESC;
  }
  uart->reg->BRR = (uint32_t)brr_of(clock, baud, PRESC_DIV[code]);
}

static bool is_ready(UART_t *uart)
{
  uint32_t isr = uart->reg->ISR;
  return (isr & USART_ISR_TEACK) && (isr & USART_ISR_REACK);
}

void UART_Init(UART_t *uart)
{
  if(uart->dir) {
    uart->dir->mode = GPIO_Mode_Output;
    GPIO_Init(uart->dir);
  }
  BUFF_Init(uart->buff);
  dma_setup(uart);
  RCC_EnableUART(uart->reg);
  // A port that wakes the core runs from its own clock, the others from the bus clock
  uint32_t clock_Hz = uart->wakeup ? RCC_WakeupUART(uart->reg) : 0;
  uart->wakeup = clock_Hz != 0;
  uart->fifo = uart->fifo && IS_UART_FIFO_INSTANCE(uart->reg);
  GPIO_InitAlternate(&UART_TX_MAP[uart->tx], false);
  GPIO_InitAlternate(&UART_RX_MAP[uart->rx], false);
  set_baudrate(uart, clock_Hz ? clock_Hz : SystemCoreClock);
  uart->reg->CR1 = 0;
  uart->reg->CR2 = 0;
  uart->reg->CR3 = 0;
  uart->reg->ICR = 0xFFFFFFFFu;
  uart->reg->RQR = USART_RQR_RXFRQ;
  // DMA TX, overrun disable, which a FIFO would not take
  uart->reg->CR3 |= USART_CR3_DMAT;
  if(uart->fifo) uart->reg->CR1 |= USART_CR1_FIFOEN;
  else uart->reg->CR3 |= USART_CR3_OVRDIS;
  switch(uart->stop_bits) {
    case UART_StopBits_0_5: uart->reg->CR2 |= USART_CR2_STOP_0; break;
    case UART_StopBits_1:   break;
    case UART_StopBits_2:   uart->reg->CR2 |= USART_CR2_STOP_1; break;
    case UART_StopBits_1_5: uart->reg->CR2 |= USART_CR2_STOP_0 | USART_CR2_STOP_1; break;
  }
  // Parity occupies the most significant bit of the word,
  // so 8 data bits with a parity bit is a 9-bit word (`M0`).
  // Leaving `M` at 8 would send 7 data bits plus parity.
  switch(uart->parity) {
    case UART_Parity_None: break;
    case UART_Parity_Odd:  uart->reg->CR1 |= USART_CR1_M0 | USART_CR1_PCE | USART_CR1_PS; break;
    case UART_Parity_Even: uart->reg->CR1 |= USART_CR1_M0 | USART_CR1_PCE; break;
  }
  if(uart->tim) {
    // Timer period of `timeout` bit times, the frame closes in its update interrupt
    uart->tim->prescaler = 100;
    uint64_t nbr =
      ((uint64_t)SystemCoreClock / uart->tim->prescaler) * uart->timeout + uart->baud / 2;
    uart->tim->auto_reload = (uint32_t)(nbr / uart->baud);
    uart->tim->Callback = (void (*)(void *))(void (*)(void))timeout_handler;
    uart->tim->callback_arg = uart;
    uart->tim->irq_priority = uart->irq_priority;
    uart->tim->one_pulse_mode = true;
    if(uart->timeout) {
      uart->tim->enable = true;
      uart->tim->enable_interrupt = true;
    }
    TIM_Init(uart->tim);
  }
  else if(uart->timeout) {
    uart->reg->RTOR = uart->timeout;
    uart->reg->CR1 |= USART_CR1_RTOIE;
    uart->reg->CR2 |= USART_CR2_RTOEN;
  }
  IRQ_ClearPendingUART(uart->reg);
  IRQ_ClearPendingDMA(uart->dma);
  IRQ_EnableDMA(uart->dma, uart->irq_priority, (IRQ_Handler_t)dma_handler, uart);
  IRQ_EnableUART(uart->reg, uart->irq_priority, (IRQ_Handler_t)irq_handler, uart);
  uart->_init = true;
  if(uart->wakeup) uart->reg->CR1 |= USART_CR1_UESM;
  uart->reg->CR1 |= USART_CR1_RXNEIE_RXFNEIE | USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
  while(!is_ready(uart)) __NOP();
}

void UART_ReInit(UART_t *uart)
{
  // Mask and clear before touching registers
  IRQ_DisableUART(uart->reg);
  IRQ_DisableDMA(uart->dma);
  IRQ_ClearPendingUART(uart->reg);
  IRQ_ClearPendingDMA(uart->dma);
  if(uart->tim) {
    TIM_InterruptDisable(uart->tim);
    TIM_Disable(uart->tim);
    IRQ_DisableTIM(uart->tim->reg);
    IRQ_ClearPendingTIM(uart->tim->reg);
  }
  uart->reg->CR1 &= ~(USART_CR1_TCIE | USART_CR1_RXNEIE_RXFNEIE | USART_CR1_RTOIE);
  uart->reg->CR2 &= ~USART_CR2_RTOEN;
  // A transfer in flight finishes first; the guards count iterations, not time
  if(uart->_tc_pending) {
    uint32_t guard = 1000000;
    while(!(uart->reg->ISR & USART_ISR_TC) && guard) {
      guard--;
      __NOP();
    }
  }
  uart->_dma.cha->CCR &= ~DMA_CCR_EN;
  uint32_t dma_guard = 100000;
  while((uart->_dma.cha->CCR & DMA_CCR_EN) && dma_guard) dma_guard--;
  DMA_ClearFlags(&uart->_dma);
  uart->_tx_busy = false;
  uart->_tc_pending = false;
  uart->_init = false;
  uart->reg->CR3 &= ~USART_CR3_DMAT;
  uart->reg->CR1 &= ~USART_CR1_UE;
  uart->reg->ICR = 0xFFFFFFFFu;
  uart->reg->RQR = USART_RQR_RXFRQ;
  // Clear once more: an edge may have landed while the registers were being torn down
  IRQ_ClearPendingUART(uart->reg);
  IRQ_ClearPendingDMA(uart->dma);
  // Gate the clock and drop the RS485 driver enable, a reinit is an abort
  RCC_DisableUART(uart->reg);
  if(uart->dir) GPIO_Rst(uart->dir);
  UART_Init(uart);
}

void UART_SetTimeout(UART_t *uart, uint16_t timeout)
{
  uart->timeout = timeout;
  if(uart->tim) {
    if(timeout) {
      TIM_SetAutoreload(uart->tim, (float)SystemCoreClock * timeout / uart->baud / 100);
      TIM_Disable(uart->tim);
      TIM_InterruptEnable(uart->tim);
      TIM_Enable(uart->tim);
    }
    else {
      TIM_InterruptDisable(uart->tim);
      TIM_ResetValue(uart->tim);
    }
    return;
  }
  if(timeout) {
    uart->reg->RTOR = timeout;
    uart->reg->CR1 |= USART_CR1_RTOIE;
    uart->reg->CR2 |= USART_CR2_RTOEN;
  }
  else {
    uart->reg->CR2 &= ~USART_CR2_RTOEN;
    uart->reg->CR1 &= ~USART_CR1_RTOIE;
  }
}

//------------------------------------------------------------------------------------------ Status

bool UART_SendCompleted(UART_t *uart) { return !uart->_tc_pending; }
bool UART_SendActive(UART_t *uart) { return uart->_tc_pending; }
bool UART_IsBusy(UART_t *uart) { return uart->_tx_busy; }
bool UART_IsFree(UART_t *uart) { return !uart->_tx_busy; }

//-------------------------------------------------------------------------------------------- Send

status_t UART_Send(UART_t *uart, const uint8_t *data, uint16_t len)
{
  if(!uart->_init) return ERR;
  if(uart->_tx_busy) return BUSY;
  // A zero-length transfer never raises transfer-complete, `_tx_busy` would stay set
  if(!len) return ERR;
  if(uart->dir) GPIO_Set(uart->dir);
  uart->_dma.cha->CCR &= ~DMA_CCR_EN;
  uart->_dma.cha->CMAR = (uint32_t)data;
  uart->_dma.cha->CNDTR = len;
  if(uart->prefix) uart->reg->TDR = uart->prefix;
  // Flags first: a short transfer can end in its interrupt before the line after the start
  uart->_tx_busy = true;
  uart->_tc_pending = true;
  uart->_dma.cha->CCR |= DMA_CCR_EN;
  return OK;
}

// Flag of `ISR` polled until it sets, `false` when the port never raises it.
// A FIFO has up to 9 bytes to send until `TC`: 8 of its own and 1 shifting out.
static bool wait_flag(UART_t *uart, uint32_t flag)
{
  for(uint32_t guard = UART_POLL_GUARD * (uart->fifo ? 9 : 1); guard; guard--) {
    if(uart->reg->ISR & flag) return true;
  }
  return false;
}

// Byte into `TDR` once it empties, no interrupt involved
static bool put_byte(UART_t *uart, uint8_t value)
{
  if(!wait_flag(uart, USART_ISR_TXE_TXFNF)) return false;
  uart->reg->TDR = value;
  return true;
}

// A transfer the DMA is still making goes out first, `CNDTR` counts down with no handler.
// Each byte it moves gives the guard back, so only a stalled transfer runs it out.
static bool dma_drain(UART_t *uart)
{
  uint32_t left = uart->_dma.cha->CNDTR;
  for(uint32_t guard = UART_POLL_GUARD; guard; guard--) {
    if(!(uart->_dma.cha->CCR & DMA_CCR_EN) || !uart->_dma.cha->CNDTR) return true;
    if(uart->_dma.cha->CNDTR == left) continue;
    left = uart->_dma.cha->CNDTR;
    guard = UART_POLL_GUARD;
  }
  return false;
}

status_t UART_SendPolled(UART_t *uart, const uint8_t *data, uint16_t len)
{
  if(!uart->_init || !len) return ERR;
  // The handlers of the port would clear the flags polled here
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  bool sent = dma_drain(uart);
  if(uart->dir) GPIO_Set(uart->dir);
  if(sent && uart->prefix) sent = put_byte(uart, uart->prefix);
  for(uint16_t i = 0; sent && i < len; i++) sent = put_byte(uart, data[i]);
  if(sent) sent = wait_flag(uart, USART_ISR_TC);
  if(uart->dir) GPIO_Rst(uart->dir);
  __set_PRIMASK(primask);
  return sent ? OK : ERR;
}

//----------------------------------------------------------------------------------------- Receive

bool UART_ReceiveCompleted(UART_t *uart) { return BUFF_MessageCount(uart->buff) != 0; }
uint16_t UART_Size(UART_t *uart) { return BUFF_Size(uart->buff); }
uint16_t UART_MessageCount(UART_t *uart) { return BUFF_MessageCount(uart->buff); }
uint16_t UART_Read(UART_t *uart, uint8_t *data) { return BUFF_Read(uart->buff, data); }
char *UART_ReadString(UART_t *uart) { return BUFF_ReadString(uart->buff); }
bool UART_Skip(UART_t *uart) { return BUFF_Skip(uart->buff); }
void UART_Clear(UART_t *uart) { BUFF_Clear(uart->buff); }
uint16_t UART_Receiving(UART_t *uart) { return uart->buff->_msg_counter; }

//------------------------------------------------------------------------------------------- Utils

uint32_t UART_CalcTime_ms(UART_t *uart, uint16_t len)
{
  uint32_t bits = 10; // start, 8 data, stop
  if(uart->parity) bits++;
  if(uart->stop_bits >= UART_StopBits_2) bits++;
  uint64_t total_bits = (uint64_t)bits * len + uart->timeout;
  return (uint32_t)((total_bits * 1000) / uart->baud);
}

//-------------------------------------------------------------------------------------------------
