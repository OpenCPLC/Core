// lib/col/buff.c

#include "buff.h"

#include "heap.h"
#include "sys.h"

//------------------------------------------------------------------------------------------- State

uint16_t BUFF_Size(const BUFF_t *buff)
{
  if(buff->_msg_head != buff->_msg_tail) return buff->_msg_size[buff->_msg_tail];
  return 0;
}

uint16_t BUFF_MessageCount(const BUFF_t *buff)
{
  // Head read once, as an interrupt may close a message between two reads
  uint16_t head = buff->_msg_head, tail = buff->_msg_tail;
  if(head >= tail) return head - tail;
  return BUFF_MSG_LIMIT - tail + head;
}

//---------------------------------------------------------------------------------------- Byte ops

bool BUFF_Append(BUFF_t *buff, uint8_t value)
{
  volatile uint8_t *next = buff->_head + 1;
  if(next >= buff->_end_memory) next = buff->memory;
  // Drop-newest: byte lost, pending data intact
  if(next == buff->_tail) {
    if(buff->Overflow) buff->Overflow();
    return false;
  }
  *buff->_head = value;
  buff->_msg_counter++;
  buff->_head = next;
  if(!buff->console_mode) buff->_echo = buff->_head;
  buff->_break_allow = true;
  return true;
}

bool BUFF_Pop(BUFF_t *buff, uint8_t *value)
{
  if(buff->_msg_counter) {
    buff->_msg_counter--;
    if(!buff->_msg_counter) buff->_break_allow = false;
    bool move_echo = buff->_head == buff->_echo;
    if(buff->_head == buff->memory) buff->_head = buff->_end_memory;
    buff->_head--;
    if(move_echo) buff->_echo = buff->_head;
    if(value) *value = *buff->_head;
    return true;
  }
  return false;
}

bool BUFF_Echo(BUFF_t *buff, char *value)
{
  if(buff->_echo == buff->_head) return false;
  if(value) *value = *buff->_echo;
  buff->_echo++;
  if(buff->_echo >= buff->_end_memory) buff->_echo = buff->memory;
  return true;
}

//----------------------------------------------------------------------------------- Message break

bool BUFF_Break(BUFF_t *buff)
{
  if(!buff->_break_allow) return false;
  uint16_t next = buff->_msg_head + 1;
  if(next >= BUFF_MSG_LIMIT) next = 0;
  // Drop-newest: message lost, pending queue intact.
  // Its bytes have to leave the ring too. `_tail` only ever advances by a recorded
  // `_msg_size`, so bytes left behind would be read as the head of the next message.
  if(next == buff->_msg_tail) {
    while(BUFF_Pop(buff, NULL));
    if(buff->Overflow) buff->Overflow();
    return false;
  }
  buff->_msg_size[buff->_msg_head] = buff->_msg_counter;
  buff->_msg_counter = 0;
  buff->_msg_head = next;
  buff->_break_allow = false;
  return true;
}

//---------------------------------------------------------------------------- Push (console-aware)

bool BUFF_Push(BUFF_t *buff, uint8_t value)
{
  if(buff->console_mode) {
    // ESC sequence: second byte
    if(buff->_esc == 1) {
      if(value == '[' || value == 'O') buff->_esc = 2;
      else buff->_esc = 0;
      return false;
    }
    // ESC sequence: terminator
    if(buff->_esc == 2) {
      if(value >= 0x40 && value <= 0x7E) buff->_esc = 0;
      return false;
    }
    // ESC start
    if(value == 0x1B) {
      buff->_esc = 1;
      return false;
    }
    // Enter: close current message
    if(value == '\r' || value == '\n') {
      if(!buff->_break_allow) return false;
      BUFF_Append(buff, '\n');
      BUFF_Break(buff);
      return true;
    }
    // FF / Ctrl+C: the line being typed goes, lines entered before it stay.
    // A lone `\f` takes its place for the echo to show, and Enter does not close it.
    if(value == '\f' || value == 0x03) {
      while(BUFF_Pop(buff, NULL));
      BUFF_Append(buff, '\f');
      buff->_break_allow = false;
      return true;
    }
    // Ctrl+S (XOFF): ignore
    if(value == 0x13) {
      return false;
    }
  }
  return BUFF_Append(buff, value);
}

//-------------------------------------------------------------------------------------------- Read

uint16_t BUFF_Read(BUFF_t *buff, uint8_t *dst)
{
  uint16_t size = BUFF_Size(buff);
  if(!size) return 0;
  uint16_t n = size;
  // Each index moves in one write: past the end, even for a moment,
  // it would hide a full buffer from the interrupt that fills it.
  while(n) {
    if(dst) *dst++ = *buff->_tail;
    volatile uint8_t *next = buff->_tail + 1;
    if(next >= buff->_end_memory) next = buff->memory;
    buff->_tail = next;
    n--;
  }
  uint16_t next = buff->_msg_tail + 1;
  if(next >= BUFF_MSG_LIMIT) next = 0;
  buff->_msg_tail = next;
  return size;
}

uint16_t BUFF_Peek(const BUFF_t *buff, uint8_t *dst)
{
  uint16_t size = BUFF_Size(buff);
  if(!size) return 0;
  uint16_t n = size;
  const volatile uint8_t *ptr = buff->_tail;
  while(n) {
    if(dst) *dst++ = *ptr;
    ptr++;
    if(ptr >= buff->_end_memory) ptr = buff->memory;
    n--;
  }
  return size;
}

bool BUFF_Skip(BUFF_t *buff)
{
  return BUFF_Read(buff, NULL) != 0;
}

char *BUFF_ReadString(BUFF_t *buff)
{
  uint16_t size = BUFF_Size(buff);
  if(!size) return NULL;
  char *str = heap_new(size + 1);
  BUFF_Read(buff, (uint8_t *)str);
  str[size] = '\0';
  return str;
}

//------------------------------------------------------------------------------------------- Clear

void BUFF_Clear(BUFF_t *buff)
{
  // A byte received halfway would leave the counter and the pointers out of step
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  buff->_tail = buff->_head;
  buff->_echo = buff->_head;
  buff->_msg_tail = buff->_msg_head;
  buff->_msg_counter = 0;
  buff->_esc = 0;
  buff->_break_allow = false;
  __set_PRIMASK(primask);
}

//-------------------------------------------------------------------------------------------------
