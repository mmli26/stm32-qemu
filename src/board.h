/*
 * Board / clock configuration.
 *
 * CONFIG_SIM_QEMU=1 (default, set by CMake option SIM_QEMU): QEMU "netduinoplus2".
 *   QEMU does not model the STM32F4 RCC, so the PLL bring-up below is skipped (its
 *   ready-flag polling would spin forever on an unimplemented register). QEMU clocks
 *   the Cortex-M core and SysTick at 168 MHz regardless.
 * CONFIG_SIM_QEMU=0: real STM32F405 with an 8 MHz HSE crystal, PLL -> 168 MHz.
 *
 * Both configurations end up with the same bus clocks, so drivers never branch on it.
 */
#pragma once

#ifndef CONFIG_SIM_QEMU
#define CONFIG_SIM_QEMU 1
#endif
#ifndef CONFIG_SEMIHOSTING
#define CONFIG_SEMIHOSTING CONFIG_SIM_QEMU
#endif

#define HSE_HZ        8000000u
#define SYSCLK_HZ   168000000u   /* PLL: 8 MHz / M(8) * N(336) / P(2)  */
#define HCLK_HZ     SYSCLK_HZ    /* AHB prescaler 1                    */
#define PCLK1_HZ    (HCLK_HZ / 4u) /* APB1 42 MHz (max 42)             */
#define PCLK2_HZ    (HCLK_HZ / 2u) /* APB2 84 MHz (max 84)             */
#if CONFIG_SIM_QEMU
/* QEMU's STM32F2xx/F4 timer model ignores the RCC tree and counts at a fixed 1 GHz
 * ("clock-frequency" property of stm32f2xx-timer). Found by measuring TIM2 against
 * SysTick in the simulator: a 10 Hz config fired at ~108 Hz. See README. */
#define TIM2CLK_HZ  1000000000u
#else
#define TIM2CLK_HZ  (PCLK1_HZ * 2u) /* APB1 timers run at 2x when APB1 prescaler != 1 */
#endif

#define UART_BAUD     115200u
#define SYSTICK_HZ    1000u      /* 1 ms tick */
#define TIM2_HZ       10u        /* heartbeat timer, 100 ms */

void system_init(void);
