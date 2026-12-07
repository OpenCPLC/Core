// plc/brd/uno/opencplc_uno.c

#include "opencplc.h"

//------------------------------------------------------------------------------------------ EEPROM

// The last pages of flash: settings, relay cycle counters, retained I/O state
#ifdef STM32G081xx
static EEPROM_t eeprom_plc = { .page_start = 62, .page_count = 2 };
static EEPROM_t eeprom_relay = { .page_start = 58, .page_count = 4 };
static EEPROM_t eeprom_io = { .page_start = 54, .page_count = 4 };
#endif
#ifdef STM32G0C1xx
static EEPROM_t eeprom_plc = { .page_start = 254, .page_count = 2 };
static EEPROM_t eeprom_relay = { .page_start = 250, .page_count = 4 };
static EEPROM_t eeprom_io = { .page_start = 246, .page_count = 4 };
#endif

//----------------------------------------------------------------------------------------- DOUT-RO

DOUT_t RO1 = { .name = "RO1", .relay = true, .gpio = { .port = GPIOB, .pin = 7 },
  .eeprom = &eeprom_relay, .save = true };
DOUT_t RO2 = { .name = "RO2", .relay = true, .gpio = { .port = GPIOB, .pin = 6 },
  .eeprom = &eeprom_relay, .save = true };
DOUT_t RO3 = { .name = "RO3", .relay = true, .gpio = { .port = GPIOB, .pin = 5 },
  .eeprom = &eeprom_relay, .save = true };
DOUT_t RO4 = { .name = "RO4", .relay = true, .gpio = { .port = GPIOB, .pin = 4 },
  .eeprom = &eeprom_relay, .save = true };

//----------------------------------------------------------------------------------------- DOUT-TO

static PWM_t to_pwm = {
  .reg = TIM1,
  .auto_reload = pwm_arr(1000, SYS_CLOCK_FREQ, PWM_Align_Center3), // 1kHz
  .channel[TIM_CH1] = TIM1_CH1_PC8,
  .channel[TIM_CH2] = TIM1_CH2_PC9,
  .channel[TIM_CH3] = TIM1_CH3_PC10,
  .channel[TIM_CH4] = TIM1_CH4_PC11,
  .align = PWM_Align_Center3
};

DOUT_t TO1 = { .name = "TO1", .pwm = &to_pwm, .channel = TIM_CH4,
  .eeprom = &eeprom_io, .save = false };
DOUT_t TO2 = { .name = "TO2", .pwm = &to_pwm, .channel = TIM_CH3,
  .eeprom = &eeprom_io, .save = false };
DOUT_t TO3 = { .name = "TO3", .pwm = &to_pwm, .channel = TIM_CH2,
  .eeprom = &eeprom_io, .save = false };
DOUT_t TO4 = { .name = "TO4", .pwm = &to_pwm, .channel = TIM_CH1,
  .eeprom = &eeprom_io, .save = false };

void TO_SetFrequency(float frequency)
{
  PWM_SetFrequency(&to_pwm, frequency);
}

//----------------------------------------------------------------------------------------- DOUT-XO

static PWM_t xo_pwm = {
  .reg = TIM2,
  .prescaler = 1000,
  .auto_reload = pwm_arr(1, SYS_CLOCK_FREQ / 1000, PWM_Align_Center3), // 1Hz
  .channel[TIM_CH1] = TIM2_CH1_PA15,
  .channel[TIM_CH2] = TIM2_CH2_PB3,
  .align = PWM_Align_Center3
};

DOUT_t XO1 = { .name = "XO1", .pwm = &xo_pwm, .channel = TIM_CH2,
  .eeprom = &eeprom_io, .save = false };
DOUT_t XO2 = { .name = "XO2", .pwm = &xo_pwm, .channel = TIM_CH1,
  .eeprom = &eeprom_io, .save = false };

void XO_SetFrequency(float frequency)
{
  PWM_SetFrequency(&xo_pwm, frequency);
}

//--------------------------------------------------------------------------------------------- DIN

// Fast counters share one timer, the board assigns the capture channels in `PLC_Init`
static PWMI_t din_pwmi = {
  .reg = TIM3,
  .prescaler = 64,
  .filter = TIM_Filter_FCLK_N2,
  .irq_priority = IRQ_Priority_High,
};

DIN_t DI1 = { .name = "DI1", .pwmi = &din_pwmi, .channel = TIM_CH1,
  .gpio = { .port = GPIOA, .pin = 6, .reverse = true }, .eeprom = &eeprom_io };
DIN_t DI2 = { .name = "DI2", .pwmi = &din_pwmi, .channel = TIM_CH2,
  .gpio = { .port = GPIOA, .pin = 7, .reverse = true }, .eeprom = &eeprom_io };
DIN_t DI3 = { .name = "DI3", .pwmi = &din_pwmi, .channel = TIM_CH3,
  .gpio = { .port = GPIOB, .pin = 0, .reverse = true }, .eeprom = &eeprom_io };
DIN_t DI4 = { .name = "DI4", .pwmi = &din_pwmi, .channel = TIM_CH4,
  .gpio = { .port = GPIOB, .pin = 1, .reverse = true }, .eeprom = &eeprom_io };

static bool din_pwmi_init;

//--------------------------------------------------------------------------------------------- AIN

// VREFINT recorded alongside the inputs makes the unit conversions ratiometric
static uint8_t ain_channels[] = {
  ADC_IN_PA0, ADC_IN_PA1, ADC_IN_PA5, ADC_IN_PB10, ADC_IN_VREFEN
};

// Sized by the longest scan the family can make of these channels:
// the driver records whole scans of what it uses, sacrificial conversions included.
#define AIN_SCAN adc_record_scan_max(sizeof(ain_channels))
#define AIN_BUFFER_SIZE adc_record_buffer_size(16000000, AIN_AVERAGE_TIME_ms, \
  AIN_SAMPLING_CYCLES, adc_oversampling_samples(AIN_OVERSAMPLING_RATIO), AIN_SCAN)
#define AIN_SAMPLES (AIN_BUFFER_SIZE / AIN_SCAN)

static uint16_t ain_buffer[AIN_BUFFER_SIZE];
static uint16_t ain_data[sizeof(ain_channels)][AIN_SAMPLES];

// HSI16 keeps the ADC at exactly 16MHz regardless of the system clock, which is what
// the `AIN_BUFFER_SIZE` window math states
static ADC_t ain_adc = {
  .irq_priority = IRQ_Priority_Low,
  .clock = ADC_Clock_HSI16,
  .prescaler = ADC_Prescaler_1,
  .record = {
    .chan = ain_channels,
    .chan_count = sizeof(ain_channels),
    .dma = DMA_CH1,
    .sampling_time = AIN_SAMPLING_TIME,
    .oversampling.enable = true,
    .oversampling.ratio = AIN_OVERSAMPLING_RATIO,
    .oversampling.shift = AIN_OVERSAMPLING_SHIFT,
    .buff = ain_buffer,
    .buff_len = AIN_BUFFER_SIZE
  }
};

// The 0-10V and 4-20mA inputs reach the pin through a 340:160 divider
AIN_t AI1 = {
  .name = "AI1",
  .data = ain_data[0],
  .count = AIN_SAMPLES,
  .resistor_up = 340,
  .resistor_down = 160,
};
AIN_t AI2 = {
  .name = "AI2",
  .data = ain_data[1],
  .count = AIN_SAMPLES,
  .resistor_up = 340,
  .resistor_down = 160,
};
AIN_t POT = { .name = "POT", .data = ain_data[3], .count = AIN_SAMPLES };
static AIN_t VCC = { .name = "VCC", .data = ain_data[2], .count = AIN_SAMPLES };
static AIN_t VREF = { .name = "VREF", .data = ain_data[4], .count = AIN_SAMPLES };

// Supply behind a 110k/10k divider, scaled here: `AIN_Voltage_V` reads past 10.25V as over-range
float VCC_Voltage_V(void)
{
  return (float)(110 + 10) / 10 * AIN_PinVoltage_V(&VCC);
}

//------------------------------------------------------------------------------------------- RS485

static uint8_t rs1_buff_buffer[RS_BUFFER_SIZE];
static BUFF_t rs1_buff = { .memory = rs1_buff_buffer, .size = RS_BUFFER_SIZE };
static GPIO_t rs1_gpio_direction = { .port = GPIOA, .pin = 4, .speed = GPIO_Speed_VeryHigh };
UART_t RS1 = {
  .reg = USART2,
  .tx = UART2_TX_PA2,
  .rx = UART2_RX_PA3,
  .dma = DMA_CH5,
  .UART_9600,
  .buff = &rs1_buff,
  .dir = &rs1_gpio_direction,
  .timeout = 40
};

static uint8_t rs2_buff_buffer[RS_BUFFER_SIZE];
static BUFF_t rs2_buff = { .memory = rs2_buff_buffer, .size = RS_BUFFER_SIZE };
static GPIO_t rs2_gpio_direction = { .port = GPIOB, .pin = 2, .speed = GPIO_Speed_VeryHigh };
UART_t RS2 = {
  .reg = USART1,
  .tx = UART1_TX_PC4,
  .rx = UART1_RX_PC5,
  .dma = DMA_CH6,
  .UART_9600,
  .buff = &rs2_buff,
  .dir = &rs2_gpio_direction,
  .timeout = 40
};

//--------------------------------------------------------------------------------------------- I2C

I2C_Master_t i2c_master = {
  .reg = I2C1,
  .scl = I2C1_SCL_PA9,
  .sda = I2C1_SDA_PA10,
  .pull_up = true,
  .irq_priority = IRQ_Priority_VeryHigh_1,
  .I2C_TIMING_100kHz
};

//----------------------------------------------------------------------------------------- RGB+BTN

static GPIO_t rgb_gpio_red = { .port = GPIOC, .pin = 7 };
static GPIO_t rgb_gpio_green = { .port = GPIOA, .pin = 11 };
static GPIO_t rgb_gpio_blue = { .port = GPIOA, .pin = 12 };

RGB_t RGB = { .red = &rgb_gpio_red, .green = &rgb_gpio_green, .blue = &rgb_gpio_blue };
DIN_t BTN = { .gpio = { .port = GPIOC, .pin = 12, .reverse = true } };

//--------------------------------------------------------------------------------------------- DBG

#ifdef STM32G081xx
static TIM_t dbg_tim = { .reg = TIM6 };
#endif
static UART_t dbg_uart = {
  .reg = USART3,
  .tx = UART3_TX_PB8,
  .rx = UART3_RX_PB9,
  .dma = DMA_CH4,
  .irq_priority = IRQ_Priority_Low,
  .UART_115200,
  #ifdef STM32G081xx
  .tim = &dbg_tim
  #endif
};

static uint8_t cache_file_buffer[2048];
static MBB_t cache_file = { .name = "cache", .buffer = cache_file_buffer,
  .limit = sizeof(cache_file_buffer) };

//--------------------------------------------------------------------------------------------- PLC

void PLC_Init(void)
{
  vrts_lock();
  // The first boot may reprogram the option bytes and reset.
  // A refused write keeps the old level, and the next boot tries again.
  (void)BOR_SetLevel(PLC_BOR_LEVEL);
  clock_init();
  systick_init(PLC_BASETIME);
  heap_init();
  (void)RTC_Init(); // a crystal that does not start leaves `RtcInit` down
  (void)CACHE_Init(&eeprom_plc); // a store that does not start leaves the cache refusing
  RGB_Init(&RGB);
  DIN_Init(&BTN);
  DBG_Init(&dbg_uart);
  CMD_AddMemBuff(&cache_file);
  #if(RGB_BASH)
  CMD_AddCommand("LED", &RGB_Bash);
  #endif
  TWI_Init(&i2c_master);
  // Relay outputs (RO)
  DOUT_Init(&RO1);
  DOUT_Init(&RO2);
  DOUT_Init(&RO3);
  DOUT_Init(&RO4);
  // Transistor outputs (TO)
  DOUT_Init(&TO1);
  DOUT_Init(&TO2);
  DOUT_Init(&TO3);
  DOUT_Init(&TO4);
  PWM_Init(&to_pwm);
  // Triac outputs (XO)
  DOUT_Init(&XO1);
  DOUT_Init(&XO2);
  PWM_Init(&xo_pwm);
  // Digital inputs (DI): fast counters share one PWMI timer (TIM3), one capture channel each
  DIN_Init(&DI1);
  if(DI1.mode == DIN_Mode_FastCounter) {
    din_pwmi.channel[TIM_CH1] = TIM3_CH1_PA6;
    din_pwmi_init = true;
  }
  DIN_Init(&DI2);
  if(DI2.mode == DIN_Mode_FastCounter) {
    din_pwmi.channel[TIM_CH2] = TIM3_CH2_PA7;
    din_pwmi_init = true;
  }
  DIN_Init(&DI3);
  if(DI3.mode == DIN_Mode_FastCounter) {
    din_pwmi.channel[TIM_CH3] = TIM3_CH3_PB0;
    din_pwmi_init = true;
  }
  DIN_Init(&DI4);
  if(DI4.mode == DIN_Mode_FastCounter) {
    din_pwmi.channel[TIM_CH4] = TIM3_CH4_PB1;
    din_pwmi_init = true;
  }
  if(din_pwmi_init) PWMI_Init(&din_pwmi);
  // Analog inputs (AI)
  ADC_Init(&ain_adc);
  (void)ADC_Record(&ain_adc); // a fixed configuration, refused only by a wrong build
  ADC_Wait(&ain_adc);
  AIN_SetVref(&VREF);
  // RS485 ports
  UART_Init(&RS1);
  UART_Init(&RS2);
  vrts_unlock();
}

void PLC_Loop(void)
{
  while(1) {
    // RGB LED and the BTN button
    RGB_Loop(&RGB);
    DIN_Loop(&BTN);
    // Relay outputs (RO)
    DOUT_Loop(&RO1);
    DOUT_Loop(&RO2);
    DOUT_Loop(&RO3);
    DOUT_Loop(&RO4);
    // Transistor outputs (TO)
    DOUT_Loop(&TO1);
    DOUT_Loop(&TO2);
    DOUT_Loop(&TO3);
    DOUT_Loop(&TO4);
    // Triac outputs (XO)
    DOUT_Loop(&XO1);
    DOUT_Loop(&XO2);
    // Digital inputs (DI)
    DIN_Loop(&DI1);
    DIN_Loop(&DI2);
    DIN_Loop(&DI3);
    DIN_Loop(&DI4);
    if(din_pwmi_init) PWMI_Loop(&din_pwmi);
    // Analog inputs (AI)
    if(ADC_IsFree(&ain_adc)) {
      if(ADC_Overruns(&ain_adc)) LOG_Debug("ADC overrun");
      else (void)ADC_LastSamples(&ain_adc, ain_data[0], AIN_SAMPLES * sizeof(ain_channels), true);
      (void)ADC_Record(&ain_adc);
    }
    let();
  }
}

void PLC_Main(void)
{
  PLC_Init();
  PLC_Loop();
}

//--------------------------------------------------------------------------------------------- RTD

static GPIO_t rtd_gpio_drdy = { .port = GPIOB, .pin = 11, .reverse = true };
static GPIO_t rtd_gpio_cs = { .port = GPIOB, .pin = 12, .reverse = true };

static SPI_Master_t rtd_spi = {
  .reg = SPI2,
  .tx_dma = DMA_CH2,
  .rx_dma = DMA_CH3,
  .irq_priority = IRQ_Priority_Medium,
  .miso = SPI2_MISO_PB14,
  .mosi = SPI2_MOSI_PB15,
  .sck = SPI2_SCK_PB13,
  .cs = &rtd_gpio_cs,
  .cs_delay = 10,
  .prescaler = SPI_Prescaler_32,
  .cpol = true,
  .cpha = true
};

MAX31865_t RTD = {
  .name = "RTD",
  .spi = &rtd_spi,
  .ready = &rtd_gpio_drdy,
  .nominal_ohms = MAX31865_Type_PT100,
  .wire = MAX31865_Wire_3,
  .reject = MAX31865_Reject_60Hz
};

void RTD_Main(void)
{
  SPI_Master_Init(&rtd_spi);
  MAX31865_Init(&RTD);
  while(1) {
    (void)MAX31865_Loop(&RTD); // a failed round keeps the last value until it expires to `NaN`
    let();
  }
}

//-------------------------------------------------------------------------------------------------
