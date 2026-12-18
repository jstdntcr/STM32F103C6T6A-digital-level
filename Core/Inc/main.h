#ifndef MAIN_H
#define MAIN_H

#include "stm32f1xx.h"

#define CPU_CLOCK_HZ 8000000u

/* Счётчик миллисекунд, который увеличивается в SysTick_Handler. */
extern volatile uint32_t milliseconds;

void delay_ms(uint32_t duration);

#endif
