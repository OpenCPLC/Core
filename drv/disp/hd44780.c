// drv/disp/hd44780.c

#include "hd44780.h"

#include "vrts.h"

//---------------------------------------------------------------------------------------- Internal

static status_t expander_write(HD44780_t *hd, uint8_t data)
{
  data |= hd->_backlight;
  if(!hd->i2c) return ERR;
  if(I2C_Master_Write(hd->i2c, hd->address, &data, 1)) return ERR;
  if(timeout(22, WAIT_&I2C_Master_IsFree, hd->i2c)) return ERR;
  return I2C_Master_Nack(hd->i2c) ? ERR : OK;
}

static status_t set_4bits(HD44780_t *hd, uint8_t value)
{
  if(expander_write(hd, value & ~HD44780_EN)) return ERR;
  if(expander_write(hd, value | HD44780_EN)) return ERR;
  if(expander_write(hd, value & ~HD44780_EN)) return ERR;
  return OK;
}

static status_t send(HD44780_t *hd, uint8_t value, uint8_t mode)
{
  uint8_t high = value & 0xF0;
  uint8_t low = (value << 4) & 0xF0;
  if(set_4bits(hd, high | mode)) return ERR;
  if(set_4bits(hd, low | mode)) return ERR;
  return OK;
}

//--------------------------------------------------------------------------------------------- API

status_t HD44780_Data(HD44780_t *hd, uint8_t value)
{
  return send(hd, value, HD44780_RS);
}

status_t HD44780_Instruction(HD44780_t *hd, uint8_t cmd)
{
  return send(hd, cmd, 0);
}

status_t HD44780_Cursor(HD44780_t *hd, uint8_t x, uint8_t y)
{
  if(x >= hd->columns) x = hd->columns - 1;
  if(y >= hd->rows) y = hd->rows - 1;
  return HD44780_Instruction(hd, HD44780_CMD_SetAddrDDRAM | (x + hd->_row_offsets[y]));
}

status_t HD44780_PutChar(HD44780_t *hd, char value, uint8_t x, uint8_t y)
{
  if(HD44780_Cursor(hd, x, y)) return ERR;
  if(HD44780_Data(hd, value)) return ERR;
  return OK;
}

status_t HD44780_Print(HD44780_t *hd, const char *str, uint8_t x, uint8_t y)
{
  if(HD44780_Cursor(hd, x, y)) return ERR;
  while(*str) {
    if(HD44780_Data(hd, *str)) return ERR;
    str++;
  }
  return OK;
}

status_t HD44780_DefineChar(HD44780_t *hd, uint8_t loc, uint8_t *charmap)
{
  loc &= 0x07;
  if(HD44780_Instruction(hd, HD44780_CMD_SetAddrCGRAM | (loc << 3))) return ERR;
  for(uint8_t i = 0; i < 8; i++) {
    if(HD44780_Data(hd, charmap[i])) return ERR;
  }
  return OK;
}

status_t HD44780_ClearDisplay(HD44780_t *hd)
{
  if(HD44780_Instruction(hd, HD44780_CMD_ClearDisplay)) return ERR;
  delay(2);
  return OK;
}

status_t HD44780_ReturnHome(HD44780_t *hd)
{
  if(HD44780_Instruction(hd, HD44780_CMD_ReturnHome)) return ERR;
  delay(2);
  return OK;
}

status_t HD44780_Execute(HD44780_t *hd, HD44780_Exec_t exec)
{
  switch(exec) {
    case HD44780_Exec_ScreenOn: hd->_display |= HD44780_Display_ScreenOn; break;
    case HD44780_Exec_ScreenOff: hd->_display &= ~HD44780_Display_ScreenOn; break;
    case HD44780_Exec_CursorOn: hd->_display |= HD44780_Display_CursorOn; break;
    case HD44780_Exec_CursorOff: hd->_display &= ~HD44780_Display_CursorOn; break;
    case HD44780_Exec_BlinkOn: hd->_display |= HD44780_Display_BlinkOn; break;
    case HD44780_Exec_BlinkOff: hd->_display &= ~HD44780_Display_BlinkOn; break;
    case HD44780_Exec_EntryLeft2Right: hd->_entry |= HD44780_Entry_Left; break;
    case HD44780_Exec_EntryRight2Left: hd->_entry &= ~HD44780_Entry_Left; break;
    case HD44780_Exec_AutoscrollOn: hd->_entry |= HD44780_Entry_ShiftIncrement; break;
    case HD44780_Exec_AutoscrollOff: hd->_entry &= ~HD44780_Entry_ShiftIncrement; break;
    case HD44780_Exec_BacklightOn: hd->_backlight = HD44780_Backlight_On; break;
    case HD44780_Exec_BacklightOff: hd->_backlight = HD44780_Backlight_Off; break;
    default: break;
  }
  switch(exec) {
    case HD44780_Exec_ScreenOn:
    case HD44780_Exec_ScreenOff:
    case HD44780_Exec_CursorOn:
    case HD44780_Exec_CursorOff:
    case HD44780_Exec_BlinkOn:
    case HD44780_Exec_BlinkOff:
      if(HD44780_Instruction(hd, HD44780_CMD_DisplayControl | hd->_display)) return ERR;
      break;
    case HD44780_Exec_ScrollLeft:
      if(HD44780_Instruction(hd, HD44780_CMD_CursorShift
        | HD44780_Move_Display
        | HD44780_Move_Left)) return ERR;
      break;
    case HD44780_Exec_ScrollRight:
      if(HD44780_Instruction(hd, HD44780_CMD_CursorShift
        | HD44780_Move_Display
        | HD44780_Move_Right)) return ERR;
      break;
    case HD44780_Exec_EntryLeft2Right:
    case HD44780_Exec_EntryRight2Left:
    case HD44780_Exec_AutoscrollOn:
    case HD44780_Exec_AutoscrollOff:
      if(HD44780_Instruction(hd, HD44780_CMD_EntryModeSet | hd->_entry)) return ERR;
      break;
    case HD44780_Exec_BacklightOn:
    case HD44780_Exec_BacklightOff:
      if(expander_write(hd, 0)) return ERR;
      break;
  }
  return OK;
}

status_t HD44780_Init(HD44780_t *hd)
{
  if(!hd->address) hd->address = 0x27;
  if(!hd->columns) hd->columns = 16;
  if(!hd->rows) hd->rows = 2;
  hd->_row_offsets[0] = 0x00;
  hd->_row_offsets[1] = 0x40;
  hd->_row_offsets[2] = 0x00 + hd->columns;
  hd->_row_offsets[3] = 0x40 + hd->columns;
  hd->_backlight = HD44780_Backlight_On;
  if(set_4bits(hd, 0x03 << 4)) return ERR;
  delay(4);
  if(set_4bits(hd, 0x03 << 4)) return ERR;
  delay(1);
  if(set_4bits(hd, 0x03 << 4)) return ERR;
  delay(1);
  if(set_4bits(hd, 0x02 << 4)) return ERR;
  uint8_t mode = HD44780_Mode_4Bit;
  if(hd->rows > 1) mode |= HD44780_Mode_2Line;
  if(hd->size5x10) mode |= HD44780_Mode_Dots5x10;
  if(HD44780_Instruction(hd, HD44780_CMD_FunctionSet | mode)) return ERR;
  hd->_display = HD44780_Display_ScreenOn;
  if(HD44780_Execute(hd, HD44780_Exec_ScreenOn)) return ERR;
  if(HD44780_Execute(hd, HD44780_Exec_CursorOff)) return ERR;
  if(HD44780_Execute(hd, HD44780_Exec_BlinkOff)) return ERR;
  if(HD44780_ClearDisplay(hd)) return ERR;
  hd->_entry = HD44780_Entry_Left;
  if(HD44780_Instruction(hd, HD44780_CMD_EntryModeSet | hd->_entry)) return ERR;
  if(HD44780_ReturnHome(hd)) return ERR;
  return OK;
}

//------------------------------------------------------------------------------------- Extra chars

status_t HD44780_DefineExtraChars(HD44780_t *hd)
{
  uint8_t nchar[8];
  nchar[7] = 0;
  // Arrow Right
  nchar[0] = 0b01000;
  nchar[1] = 0b01100;
  nchar[2] = 0b01110;
  nchar[3] = 0b01111;
  nchar[4] = 0b01110;
  nchar[5] = 0b01100;
  nchar[6] = 0b01000;
  if(HD44780_DefineChar(hd, HD44780_Char_ArrowRight, nchar)) return ERR;
  // Arrow Left
  nchar[0] = 0b00010;
  nchar[1] = 0b00110;
  nchar[2] = 0b01110;
  nchar[3] = 0b11110;
  nchar[4] = 0b01110;
  nchar[5] = 0b00110;
  nchar[6] = 0b00010;
  if(HD44780_DefineChar(hd, HD44780_Char_ArrowLeft, nchar)) return ERR;
  // Arrow Up
  nchar[0] = 0b00100;
  nchar[1] = 0b01110;
  nchar[2] = 0b11111;
  nchar[3] = 0b00000;
  nchar[4] = 0b00100;
  nchar[5] = 0b01110;
  nchar[6] = 0b11111;
  if(HD44780_DefineChar(hd, HD44780_Char_ArrowUp, nchar)) return ERR;
  // Arrow Down
  nchar[0] = 0b11111;
  nchar[1] = 0b01110;
  nchar[2] = 0b00100;
  nchar[3] = 0b00000;
  nchar[4] = 0b11111;
  nchar[5] = 0b01110;
  nchar[6] = 0b00100;
  if(HD44780_DefineChar(hd, HD44780_Char_ArrowDown, nchar)) return ERR;
  // Checkbox Checked
  nchar[0] = 0b00000;
  nchar[1] = 0b11111;
  nchar[2] = 0b11111;
  nchar[3] = 0b11111;
  nchar[4] = 0b11111;
  nchar[5] = 0b11111;
  nchar[6] = 0b00000;
  if(HD44780_DefineChar(hd, HD44780_Char_BoxSet, nchar)) return ERR;
  // Checkbox Unchecked
  nchar[0] = 0b00000;
  nchar[1] = 0b11111;
  nchar[2] = 0b10001;
  nchar[3] = 0b10001;
  nchar[4] = 0b10001;
  nchar[5] = 0b11111;
  nchar[6] = 0b00000;
  if(HD44780_DefineChar(hd, HD44780_Char_BoxRst, nchar)) return ERR;
  // Degree
  nchar[0] = 0b01110;
  nchar[1] = 0b01010;
  nchar[2] = 0b01110;
  nchar[3] = 0b00000;
  nchar[4] = 0b00000;
  nchar[5] = 0b00000;
  nchar[6] = 0b00000;
  if(HD44780_DefineChar(hd, HD44780_Char_Degree, nchar)) return ERR;
  if(HD44780_ReturnHome(hd)) return ERR;
  return OK;
}

//-------------------------------------------------------------------------------------------------
