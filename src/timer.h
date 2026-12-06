#pragma once
#include <stdint.h>

void tim2_init(uint32_t timer_clk_hz, uint32_t irq_hz);   /* periodic update interrupt */
extern volatile uint32_t g_tim2_count;
