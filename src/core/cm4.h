/*
 * Cortex-M4 core peripherals (System Control Space, 0xE000E000). A tiny subset of
 * CMSIS core_cm4.h, written out so every register access in this project is visible.
 * Reference: ARMv7-M Architecture Reference Manual, section B3.
 */
#pragma once
#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))

/* SysTick */
#define SYST_CSR    REG32(0xE000E010u)   /* control and status */
#define SYST_RVR    REG32(0xE000E014u)   /* reload value       */
#define SYST_CVR    REG32(0xE000E018u)   /* current value      */
#define SYST_CSR_ENABLE    (1u << 0)
#define SYST_CSR_TICKINT   (1u << 1)
#define SYST_CSR_CLKSOURCE (1u << 2)     /* 1 = processor clock */

/* NVIC: one bit per external IRQ, 32 per word */
#define NVIC_ISER(n) REG32(0xE000E100u + 4u * (n))
#define NVIC_ICER(n) REG32(0xE000E180u + 4u * (n))
#define NVIC_IPR8(n) (*(volatile uint8_t *)(0xE000E400u + (n)))   /* byte-wide priority */

static inline void nvic_enable_irq(unsigned irqn)  { NVIC_ISER(irqn >> 5) = 1u << (irqn & 31u); }
static inline void nvic_disable_irq(unsigned irqn) { NVIC_ICER(irqn >> 5) = 1u << (irqn & 31u); }
/* STM32F4 implements 4 priority bits, held in the top nibble of each byte. */
static inline void nvic_set_priority(unsigned irqn, unsigned prio) { NVIC_IPR8(irqn) = (uint8_t)(prio << 4); }

/* System Control Block */
#define SCB_ICSR    REG32(0xE000ED04u)
#define SCB_VTOR    REG32(0xE000ED08u)
#define SCB_AIRCR   REG32(0xE000ED0Cu)
#define SCB_CCR     REG32(0xE000ED14u)
#define SCB_SHCSR   REG32(0xE000ED24u)
#define SCB_CFSR    REG32(0xE000ED28u)   /* UFSR:BFSR:MMFSR */
#define SCB_HFSR    REG32(0xE000ED2Cu)
#define SCB_MMFAR   REG32(0xE000ED34u)
#define SCB_BFAR    REG32(0xE000ED38u)
#define SCB_CPACR   REG32(0xE000ED88u)

#define SCB_CCR_UNALIGN_TRP   (1u << 3)
#define SCB_CCR_DIV_0_TRP     (1u << 4)
#define SCB_SHCSR_MEMFAULTENA (1u << 16)
#define SCB_SHCSR_BUSFAULTENA (1u << 17)
#define SCB_SHCSR_USGFAULTENA (1u << 18)
#define SCB_AIRCR_VECTKEY     (0x05FAu << 16)
#define SCB_AIRCR_SYSRESETREQ (1u << 2)

/* CFSR bits we decode in the fault handler */
#define CFSR_UNDEFINSTR  (1u << 16)
#define CFSR_INVSTATE    (1u << 17)
#define CFSR_UNALIGNED   (1u << 24)
#define CFSR_DIVBYZERO   (1u << 25)
#define CFSR_PRECISERR   (1u << 9)
#define CFSR_BFARVALID   (1u << 15)
