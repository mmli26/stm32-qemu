#pragma once
#include <stdint.h>

void systick_init(uint32_t core_hz, uint32_t tick_hz);
uint32_t millis(void);
void delay_ms(uint32_t ms);
extern volatile uint32_t g_ticks;     /* incremented by SysTick_Handler */
