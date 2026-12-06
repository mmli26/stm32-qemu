/*
 * STM32F405 peripheral registers used by this firmware (subset of the vendor
 * stm32f405xx.h). Addresses and bit positions: RM0090 Reference Manual.
 */
#pragma once
#include "core/cm4.h"

/* ---- RCC (reset and clock control) ------------------------------------- */
#define RCC_BASE        0x40023800u
#define RCC_CR          REG32(RCC_BASE + 0x00)
#define RCC_PLLCFGR     REG32(RCC_BASE + 0x04)
#define RCC_CFGR        REG32(RCC_BASE + 0x08)
#define RCC_AHB1ENR     REG32(RCC_BASE + 0x30)
#define RCC_APB1ENR     REG32(RCC_BASE + 0x40)
#define RCC_APB2ENR     REG32(RCC_BASE + 0x44)

#define RCC_CR_HSEON        (1u << 16)
#define RCC_CR_HSERDY       (1u << 17)
#define RCC_CR_PLLON        (1u << 24)
#define RCC_CR_PLLRDY       (1u << 25)
#define RCC_CFGR_SW_PLL     (2u << 0)
#define RCC_CFGR_SWS_MASK   (3u << 2)
#define RCC_CFGR_SWS_PLL    (2u << 2)
#define RCC_AHB1ENR_GPIOAEN (1u << 0)
#define RCC_APB1ENR_TIM2EN  (1u << 0)
#define RCC_APB2ENR_USART1EN (1u << 4)

/* ---- Flash interface (wait states must rise before SYSCLK does) --------- */
#define FLASH_ACR       REG32(0x40023C00u)
#define FLASH_ACR_LATENCY_5WS (5u << 0)
#define FLASH_ACR_PRFTEN      (1u << 8)
#define FLASH_ACR_ICEN        (1u << 9)
#define FLASH_ACR_DCEN        (1u << 10)

/* ---- GPIOA -------------------------------------------------------------- */
#define GPIOA_BASE      0x40020000u
#define GPIOA_MODER     REG32(GPIOA_BASE + 0x00)
#define GPIOA_OSPEEDR   REG32(GPIOA_BASE + 0x08)
#define GPIOA_PUPDR     REG32(GPIOA_BASE + 0x0C)
#define GPIOA_AFRH      REG32(GPIOA_BASE + 0x24)

/* ---- USART1 (APB2) ------------------------------------------------------ */
#define USART1_BASE     0x40011000u
#define USART1_SR       REG32(USART1_BASE + 0x00)
#define USART1_DR       REG32(USART1_BASE + 0x04)
#define USART1_BRR      REG32(USART1_BASE + 0x08)
#define USART1_CR1      REG32(USART1_BASE + 0x0C)
#define USART_SR_ORE    (1u << 3)
#define USART_SR_RXNE   (1u << 5)
#define USART_SR_TXE    (1u << 7)
#define USART_CR1_RE    (1u << 2)
#define USART_CR1_TE    (1u << 3)
#define USART_CR1_RXNEIE (1u << 5)
#define USART_CR1_UE    (1u << 13)

/* ---- TIM2 (APB1, 32-bit general purpose timer) -------------------------- */
#define TIM2_BASE       0x40000000u
#define TIM2_CR1        REG32(TIM2_BASE + 0x00)
#define TIM2_DIER       REG32(TIM2_BASE + 0x0C)
#define TIM2_SR         REG32(TIM2_BASE + 0x10)
#define TIM2_EGR        REG32(TIM2_BASE + 0x14)
#define TIM2_CNT        REG32(TIM2_BASE + 0x24)
#define TIM2_PSC        REG32(TIM2_BASE + 0x28)
#define TIM2_ARR        REG32(TIM2_BASE + 0x2C)
#define TIM_CR1_CEN     (1u << 0)
#define TIM_DIER_UIE    (1u << 0)
#define TIM_SR_UIF      (1u << 0)
#define TIM_EGR_UG      (1u << 0)

/* ---- IRQ numbers (position in the vector table minus 16) --------------- */
#define TIM2_IRQn       28u
#define USART1_IRQn     37u
#define IRQ_COUNT       82u   /* STM32F405 has 82 maskable interrupts */
