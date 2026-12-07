// hal/stm32g4/sys/startup.h

#ifndef STARTUP_H_
#define STARTUP_H_

#include <stdint.h>

#include <system_stm32g4xx.h>
#include <stm32g4xx.h>

#include "xdef.h"

// Default handler, an application definition of the same name replaces it
#define STARTUP_WEAK __attribute__((weak))

//-------------------------------------------------------------------------------------------- EXTI

extern void (* volatile EXTI0_Cb)(void *);  extern void * volatile EXTI0_CbArg;
extern void (* volatile EXTI1_Cb)(void *);  extern void * volatile EXTI1_CbArg;
extern void (* volatile EXTI2_Cb)(void *);  extern void * volatile EXTI2_CbArg;
extern void (* volatile EXTI3_Cb)(void *);  extern void * volatile EXTI3_CbArg;
extern void (* volatile EXTI4_Cb)(void *);  extern void * volatile EXTI4_CbArg;
extern void (* volatile EXTI5_Cb)(void *);  extern void * volatile EXTI5_CbArg;
extern void (* volatile EXTI6_Cb)(void *);  extern void * volatile EXTI6_CbArg;
extern void (* volatile EXTI7_Cb)(void *);  extern void * volatile EXTI7_CbArg;
extern void (* volatile EXTI8_Cb)(void *);  extern void * volatile EXTI8_CbArg;
extern void (* volatile EXTI9_Cb)(void *);  extern void * volatile EXTI9_CbArg;
extern void (* volatile EXTI10_Cb)(void *); extern void * volatile EXTI10_CbArg;
extern void (* volatile EXTI11_Cb)(void *); extern void * volatile EXTI11_CbArg;
extern void (* volatile EXTI12_Cb)(void *); extern void * volatile EXTI12_CbArg;
extern void (* volatile EXTI13_Cb)(void *); extern void * volatile EXTI13_CbArg;
extern void (* volatile EXTI14_Cb)(void *); extern void * volatile EXTI14_CbArg;
extern void (* volatile EXTI15_Cb)(void *); extern void * volatile EXTI15_CbArg;

//--------------------------------------------------------------------------------------------- DMA

// `DMA_CH1` to `DMA_CH8` are the channels of DMA1, `DMA_CH9` to `DMA_CH16` those of DMA2
extern void (* volatile DMA_CH1_Cb)(void *);  extern void * volatile DMA_CH1_CbArg;
extern void (* volatile DMA_CH2_Cb)(void *);  extern void * volatile DMA_CH2_CbArg;
extern void (* volatile DMA_CH3_Cb)(void *);  extern void * volatile DMA_CH3_CbArg;
extern void (* volatile DMA_CH4_Cb)(void *);  extern void * volatile DMA_CH4_CbArg;
extern void (* volatile DMA_CH5_Cb)(void *);  extern void * volatile DMA_CH5_CbArg;
extern void (* volatile DMA_CH6_Cb)(void *);  extern void * volatile DMA_CH6_CbArg;
extern void (* volatile DMA_CH7_Cb)(void *);  extern void * volatile DMA_CH7_CbArg;
extern void (* volatile DMA_CH8_Cb)(void *);  extern void * volatile DMA_CH8_CbArg;
extern void (* volatile DMA_CH9_Cb)(void *);  extern void * volatile DMA_CH9_CbArg;
extern void (* volatile DMA_CH10_Cb)(void *); extern void * volatile DMA_CH10_CbArg;
extern void (* volatile DMA_CH11_Cb)(void *); extern void * volatile DMA_CH11_CbArg;
extern void (* volatile DMA_CH12_Cb)(void *); extern void * volatile DMA_CH12_CbArg;
extern void (* volatile DMA_CH13_Cb)(void *); extern void * volatile DMA_CH13_CbArg;
extern void (* volatile DMA_CH14_Cb)(void *); extern void * volatile DMA_CH14_CbArg;
extern void (* volatile DMA_CH15_Cb)(void *); extern void * volatile DMA_CH15_CbArg;
extern void (* volatile DMA_CH16_Cb)(void *); extern void * volatile DMA_CH16_CbArg;

//--------------------------------------------------------------------------------------------- TIM

extern void (* volatile TIM1_Cb)(void *);   extern void * volatile TIM1_CbArg;
extern void (* volatile TIM2_Cb)(void *);   extern void * volatile TIM2_CbArg;
extern void (* volatile TIM3_Cb)(void *);   extern void * volatile TIM3_CbArg;
extern void (* volatile TIM4_Cb)(void *);   extern void * volatile TIM4_CbArg;
extern void (* volatile TIM5_Cb)(void *);   extern void * volatile TIM5_CbArg;
extern void (* volatile TIM6_Cb)(void *);   extern void * volatile TIM6_CbArg;
extern void (* volatile TIM7_Cb)(void *);   extern void * volatile TIM7_CbArg;
extern void (* volatile TIM8_Cb)(void *);   extern void * volatile TIM8_CbArg;
extern void (* volatile TIM15_Cb)(void *);  extern void * volatile TIM15_CbArg;
extern void (* volatile TIM16_Cb)(void *);  extern void * volatile TIM16_CbArg;
extern void (* volatile TIM17_Cb)(void *);  extern void * volatile TIM17_CbArg;
extern void (* volatile TIM20_Cb)(void *);  extern void * volatile TIM20_CbArg;
extern void (* volatile LPTIM1_Cb)(void *); extern void * volatile LPTIM1_CbArg;

//-------------------------------------------------------------------------------------------- UART

extern void (* volatile USART1_Cb)(void *);  extern void * volatile USART1_CbArg;
extern void (* volatile USART2_Cb)(void *);  extern void * volatile USART2_CbArg;
extern void (* volatile USART3_Cb)(void *);  extern void * volatile USART3_CbArg;
extern void (* volatile UART4_Cb)(void *);   extern void * volatile UART4_CbArg;
extern void (* volatile UART5_Cb)(void *);   extern void * volatile UART5_CbArg;
extern void (* volatile LPUART1_Cb)(void *); extern void * volatile LPUART1_CbArg;

//--------------------------------------------------------------------------------------------- ADC

extern void (* volatile ADC_Cb)(void *); extern void * volatile ADC_CbArg;

//--------------------------------------------------------------------------------------------- I2C

extern void (* volatile I2C1_Cb)(void *); extern void * volatile I2C1_CbArg;
extern void (* volatile I2C1_ErrCb)(void *);
extern void (* volatile I2C2_Cb)(void *); extern void * volatile I2C2_CbArg;
extern void (* volatile I2C2_ErrCb)(void *);
extern void (* volatile I2C3_Cb)(void *); extern void * volatile I2C3_CbArg;
extern void (* volatile I2C3_ErrCb)(void *);
extern void (* volatile I2C4_Cb)(void *); extern void * volatile I2C4_CbArg;
extern void (* volatile I2C4_ErrCb)(void *);

//--------------------------------------------------------------------------------------------- SPI

extern void (* volatile SPI1_Cb)(void *); extern void * volatile SPI1_CbArg;
extern void (* volatile SPI2_Cb)(void *); extern void * volatile SPI2_CbArg;
extern void (* volatile SPI3_Cb)(void *); extern void * volatile SPI3_CbArg;

//--------------------------------------------------------------------------------------------- USB

extern void (* volatile USB_Cb)(void *); extern void * volatile USB_CbArg;

//-------------------------------------------------------------------------------------------------
#endif
